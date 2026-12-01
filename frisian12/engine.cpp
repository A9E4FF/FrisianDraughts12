// 12x12 Frisian draughts engine: alpha-beta search with a material evaluation.
//
// This is the first playing engine for N x N Frisian draughts (N = 10 or 12).
// It uses the move generator in movegen.cpp, which is checked against the
// Python reference (frisian_ref.py).  The evaluation is material only; there is
// no pattern or neural net yet.  Scan's bitboard port is a later step.
//
// Build (Linux):    g++ -std=c++17 -O2 -o engine engine.cpp
// Build (Windows):  x86_64-w64-mingw32-g++ -std=c++17 -O2 -static -o frisian12.exe engine.cpp
//
// Text protocol on stdin/stdout, one command per line:
//   new N           start a new game on an N x N board (10 or 12)
//   show            print the board
//   moves           list the legal moves
//   move M          play M, a move written like "27>38(21,26)" or "27>38"
//   go D            search to depth D (default 6) and play the best move
//   quit
// Squares are numbered 1..N*N/2 row by row from the top, as in frisian_ref.py.

#define FR_NO_MAIN
#include "movegen.cpp"

#include <chrono>
#include <cstdio>
#include <iostream>
#include <sstream>

namespace fr {

constexpr int MAN_SCORE = 100;
constexpr int KING_SCORE = 199; // a king is worth just under two men, as in the rules
constexpr int WIN = 100000;

// Score from the point of view of the side to move.
int evaluate(const Board & b) {
   int s = 0;
   for (int i = 0; i < b.nsq; i++) {
      int8_t p = b.sq[i];
      if (p == Empty) continue;
      int v = is_king(p) ? KING_SCORE : MAN_SCORE;
      s += owned_by(p, b.side) ? v : -v;
   }
   return s;
}

struct Searcher {
   long long nodes = 0;

   // negamax with alpha-beta; no move ordering beyond captures first (in the move list)
   int search(const Board & b, int depth, int alpha, int beta, int ply) {
      nodes++;
      auto moves = legal_moves(b);
      if (moves.empty()) return -WIN + ply; // no move: the side to move has lost
      if (depth == 0) return evaluate(b);
      int best = -WIN * 2;
      for (auto & m : moves) {
         int score = -search(apply(b, m), depth - 1, -beta, -alpha, ply + 1);
         if (score > best) best = score;
         if (best > alpha) alpha = best;
         if (alpha >= beta) break;
      }
      return best;
   }

   // the best root move, or -1 if there are no moves
   int root(const Board & b, int depth, Move & out, int & score) {
      auto moves = legal_moves(b);
      if (moves.empty()) return -1;
      int alpha = -WIN * 2, beta = WIN * 2;
      int best = -1;
      for (size_t i = 0; i < moves.size(); i++) {
         int s = -search(apply(b, moves[i]), depth - 1, -beta, -alpha, 1);
         if (best < 0 || s > score) {
            score = s;
            best = (int)i;
         }
         if (s > alpha) alpha = s;
      }
      out = moves[best];
      return best;
   }
};

// Find the legal move whose canonical text matches `text`, which may omit the captured list.
bool find_move(const Board & b, const std::string & text, Move & out) {
   for (auto & m : legal_moves(b)) {
      std::string full = canonical(m);
      if (full == text) { out = m; return true; }
      auto paren = full.find('(');
      if (paren != std::string::npos && full.substr(0, paren) == text && m.caps.size() > 0) {
         out = m;
         return true;
      }
   }
   return false;
}

void show(const Board & b) {
   // print the board: rows top to bottom, dark squares show their number
   for (int r = 0; r < b.n; r++) {
      for (int c = 0; c < b.n; c++) {
         int idx = index_of(b.n, r, c);
         if (idx < 0) {
            std::printf("  .  ");
            continue;
         }
         char ch = '.';
         switch (b.sq[idx]) {
            case WMan: ch = 'w'; break;
            case WKing: ch = 'W'; break;
            case BMan: ch = 'b'; break;
            case BKing: ch = 'B'; break;
            default: break;
         }
         std::printf("%c%-4d", ch, idx + 1);
      }
      std::printf("\n");
   }
   std::printf("%s to move\n", b.side == White ? "White (w)" : "Black (b)");
}

} // namespace fr

int main() {
   fr::Board board = fr::start_position(12);
   std::string line;
   std::printf("12x12 Frisian draughts, material engine. Type: new N | show | moves | move M | go D | quit\n");
   while (std::getline(std::cin, line)) {
      std::istringstream in(line);
      std::string cmd;
      in >> cmd;
      if (cmd.empty()) continue;
      if (cmd == "quit") break;
      if (cmd == "new") {
         int n = 12;
         in >> n;
         if (n != 10 && n != 12) { std::printf("N must be 10 or 12\n"); continue; }
         board = fr::start_position(n);
         fr::show(board);
      } else if (cmd == "show") {
         fr::show(board);
      } else if (cmd == "moves") {
         auto moves = fr::legal_moves(board);
         for (auto & m : moves) std::printf("%s ", fr::canonical(m).c_str());
         std::printf("\n%zu moves\n", moves.size());
      } else if (cmd == "move") {
         std::string text;
         in >> text;
         fr::Move m;
         if (!fr::find_move(board, text, m)) { std::printf("illegal or unknown move: %s\n", text.c_str()); continue; }
         board = fr::apply(board, m);
         fr::show(board);
      } else if (cmd == "go") {
         int depth = 6;
         in >> depth;
         fr::Searcher s;
         fr::Move best;
         int score = 0;
         auto t0 = std::chrono::steady_clock::now();
         if (s.root(board, depth, best, score) < 0) {
            std::printf("no legal moves: the side to move has lost\n");
            continue;
         }
         double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
         std::printf("bestmove %s score %d depth %d nodes %lld time %.2fs\n",
                     fr::canonical(best).c_str(), score, depth, s.nodes, secs);
         board = fr::apply(board, best);
         fr::show(board);
      } else {
         std::printf("unknown command: %s\n", cmd.c_str());
      }
      std::fflush(stdout);
   }
   return 0;
}
