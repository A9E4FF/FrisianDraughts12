// WebAssembly entry point for the Frisian draughts engine.
//
// analyze(moves, ms) takes the game so far as space separated move strings
// from the start position and returns JSON with the board, the side to move,
// the legal moves and, when ms > 0, the engine's chosen move.
//
// The browser build is single-threaded. Plain std::string is used instead of
// iostreams: libc++ with -fno-rtti throws std::bad_cast when a stream is built.

#include <emscripten/emscripten.h>

#include <string>

#include "../src/bit.hpp"
#include "../src/book.hpp"
#include "../src/common.hpp"
#include "../src/eval.hpp"
#include "../src/fen.hpp"
#include "../src/game.hpp"
#include "../src/gen.hpp"
#include "../src/hash.hpp"
#include "../src/list.hpp"
#include "../src/move.hpp"
#include "../src/pos.hpp"
#include "../src/search.hpp"
#include "../src/tt.hpp"
#include "../src/var.hpp"

namespace {

bool G_Ready = false;
std::string G_Out;
int G_Depth = 0; // search depth limit in plies; 0 = no limit (time only)

void init_engine() {

   if (G_Ready) return;

   bit::init();
   hash::init();
   pos::init();
   var::init(); // defaults, then the settings the browser build needs

   var::set("variant", "frisian");
   var::set("threads", "1");
   var::set("book", "false");
   var::set("book-ply", "6");
   var::set("book-margin", "4");
   var::set("tt-size", "20");  // 2^20 entries, about 16 MB
   var::set("bb-size", "0");
   var::set("dxp-server", "false");
   var::update();

   bit::init(); // depends on the variant

   book::init(); // stub: no book on 72 squares
   eval_init();
   G_TT.set_size(var::TT_Size);

   G_Ready = true;
}

std::string esc(const std::string & s) {
   std::string r;
   for (char c : s) {
      if (c == '"' || c == '\\') r += '\\';
      r += c;
   }
   return r;
}

std::string side_name(Side sd) { return (sd == White) ? "w" : "b"; }

// board: 72 characters in standard numbering 1..72
// w = white man, W = white king, b = black man, B = black king, . = empty

std::string board_string(const Pos & pos) {

   std::string s;
   for (int std = 1; std <= 72; std++) {

      Square sq = square_from_std(std);
      char c = '.';

      switch (pos::piece_side(pos, sq)) {
      case White_Man:  c = 'w'; break;
      case White_King: c = 'W'; break;
      case Black_Man:  c = 'b'; break;
      case Black_King: c = 'B'; break;
      default:         c = '.'; break;
      }

      s += c;
   }
   return s;
}

// split on blanks

std::vector<std::string> split(const char * text) {

   std::vector<std::string> v;
   std::string cur;

   for (const char * p = text; ; p++) {
      if (*p == ' ' || *p == '\0' || *p == '\n' || *p == '\t') {
         if (!cur.empty()) v.push_back(cur);
         cur.clear();
         if (*p == '\0') break;
      } else {
         cur += *p;
      }
   }
   return v;
}

const char * result_json(const std::string & json) {
   G_Out = json;
   return G_Out.c_str();
}

// Lidraughts-style FEN, e.g. "W:W31,32,K40:B1,2:H0:F1". Keeps the side and piece
// fields; the H (halfmove) and F (fullmove) fields are dropped because the
// engine's parser does not read them.
std::string clean_fen(const std::string & fen) {

   std::string out;
   std::string part;

   for (size_t i = 0; i <= fen.size(); i++) {
      if (i == fen.size() || fen[i] == ':') {
         bool keep = !part.empty() && (part == "W" || part == "B"
                     || ((part[0] == 'W' || part[0] == 'B') && part.size() > 1
                         && (part[1] == 'K' || (part[1] >= '0' && part[1] <= '9'))));
         if (keep) out += (out.empty() ? "" : ":") + part;
         part.clear();
      } else {
         part += fen[i];
      }
   }
   return out;
}

} // namespace

extern "C" {

// Board geometry: file and rank (0..11) of every standard square 1..72.
EMSCRIPTEN_KEEPALIVE
const char * geometry() {

   init_engine();

   std::string s = "{\"geo\":[";
   for (int std = 1; std <= 72; std++) {
      Square sq = square_from_std(std);
      if (std > 1) s += ",";
      s += "[" + std::to_string(square_file(sq)) + "," + std::to_string(square_rank(sq)) + "]";
   }
   s += "]}";

   return result_json(s);
}

static const char * run(const Pos * start, const char * moves_text, int ms, bool use_book);

// search depth limit for the following analyze calls (0 = no limit)
EMSCRIPTEN_KEEPALIVE
void set_depth(int depth) {
   G_Depth = (depth > 0 && depth <= 60) ? depth : 0;
}

// analysis from any position: fen is a Lidraughts-style FEN, moves are applied to it
EMSCRIPTEN_KEEPALIVE
const char * analyze_fen(const char * fen, const char * moves_text, int ms) {

   init_engine();

   Pos start;
   try {
      start = pos_from_fen(clean_fen(fen ? fen : ""));
   } catch (...) {
      return result_json("{\"error\":\"bad FEN\"}");
   }
   return run(&start, moves_text, ms, true);
}

EMSCRIPTEN_KEEPALIVE
const char * analyze(const char * moves_text, int ms) {
   return run(nullptr, moves_text, ms, true);
}

// same, but the opening book is not used (for testing the search)
EMSCRIPTEN_KEEPALIVE
const char * analyze_nobook(const char * moves_text, int ms) {
   return run(nullptr, moves_text, ms, false);
}

static const char * run(const Pos * start, const char * moves_text, int ms, bool use_book) {

   init_engine();

   Game game;
   if (start) game.init(*start); else game.clear();

   std::vector<std::string> tokens = split(moves_text ? moves_text : "");

   for (const std::string & token : tokens) {

      Pos pos = game.pos();
      bool ok = true;
      Move mv = move::None;

      try {
         mv = move::from_string(token, pos);
      } catch (...) {
         ok = false;
      }

      if (!ok || !move::is_legal(mv, pos)) {
         return result_json("{\"error\":\"illegal move: " + esc(token) + "\"}");
      }

      game.add_move(mv);
   }

   Pos pos = game.pos();
   bool over = game.is_end(false);

   std::string s = "{";
   s += "\"board\":\"" + board_string(pos) + "\",";
   s += "\"turn\":\"" + side_name(pos.turn()) + "\",";
   s += "\"over\":" + std::string(over ? "true" : "false") + ",";
   s += "\"result\":" + (over ? std::to_string(game.result(false, White)) : std::string("null")) + ",";

   // legal moves

   s += "\"legal\":[";

   if (!over) {

      List list;
      gen_moves(list, pos);

      for (int i = 0; i < list.size(); i++) {

         Move mv = list[i];

         Square from = move::from(mv, pos);
         Square to   = move::to(mv, pos);
         Bit    caps = move::captured(mv, pos);

         if (i > 0) s += ",";

         s += "{\"n\":\"" + esc(move::to_string(mv, pos)) + "\"";
         s += ",\"from\":" + std::to_string(square_to_std(from));
         s += ",\"to\":" + std::to_string(square_to_std(to));
         s += ",\"caps\":[";

         bool first = true;
         for (Square sq : caps) {
            if (!first) s += ",";
            first = false;
            s += std::to_string(square_to_std(sq));
         }
         s += "]}";
      }
   }

   s += "],";

   // engine move

   s += "\"engine\":null";

   if (!over && ms > 0) {

      Search_Input si;
      si.move   = true;
      si.book   = use_book;
      si.input  = false;
      si.output = Output_None;
      si.time   = ms / 1000.0;
      si.depth  = (G_Depth > 0) ? Depth(G_Depth) : Depth_Max;

      Search_Output so;
      search(so, game.node(), si);

      Move mv = so.move;

      if (mv == move::None) {
         List list;
         gen_moves(list, pos);
         if (list.size() > 0) mv = list[0];
      }

      if (mv != move::None) {
         s = "{";
         s += "\"board\":\"" + board_string(pos) + "\",";
         s += "\"turn\":\"" + side_name(pos.turn()) + "\",";
         s += "\"over\":false,\"legal\":[],";
         s += "\"engine\":\"" + esc(move::to_string(mv, pos)) + "\",";
         s += "\"score\":" + std::to_string(int(so.score)) + ",";
         s += "\"depth\":" + std::to_string(int(so.depth)) + ",";
         s += "\"nodes\":" + std::to_string(so.node);
         s += "}";
         return result_json(s);
      }
   }

   s += "}";

   return result_json(s);
}

} // extern "C"
