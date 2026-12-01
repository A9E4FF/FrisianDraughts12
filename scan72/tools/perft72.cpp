#include <cstdio>
#include <cstdlib>
#include "bit.hpp"
#include "common.hpp"
#include "gen.hpp"
#include "hash.hpp"
#include "libmy.hpp"
#include "list.hpp"
#include "move.hpp"
#include "pos.hpp"
#include "var.hpp"

static unsigned long long perft(const Pos & pos, int depth) {
   if (depth == 0) return 1;
   List list;
   gen_moves(list, pos);
   if (depth == 1) return list.size();
   unsigned long long n = 0;
   for (Move mv : list) n += perft(pos.succ(mv), depth - 1);
   return n;
}

#include <random>
#include <string>
#include <vector>
#include <algorithm>

static std::string canon(const Pos & pos, Move mv) {
   std::string s = std::to_string(square_to_std(move::from(mv, pos))) + ">" + std::to_string(square_to_std(move::to(mv, pos)));
   std::vector<int> caps;
   for (Square sq : move::captured(mv, pos)) caps.push_back(square_to_std(sq));
   std::sort(caps.begin(), caps.end());
   if (!caps.empty()) {
      s += "(";
      for (size_t i = 0; i < caps.size(); i++) { if (i) s += ","; s += std::to_string(caps[i]); }
      s += ")";
   }
   return s;
}

// random games: for each position print the sorted move list and the move played
static void walk(int games, unsigned seed, const char * out) {
   std::mt19937 rng(seed);
   FILE * f = fopen(out, "w");
   for (int g = 0; g < games; g++) {
      Pos pos = pos::Start;
      fprintf(f, "G\n");
      for (int ply = 0; ply < 400; ply++) {
         List list;
         gen_moves(list, pos);
         std::vector<std::string> names;
         std::vector<Move> mvs;
         for (Move mv : list) { names.push_back(canon(pos, mv)); mvs.push_back(mv); }
         std::vector<size_t> order(names.size());
         for (size_t i = 0; i < order.size(); i++) order[i] = i;
         std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return names[a] < names[b]; });
         fprintf(f, "P\t");
         for (size_t k = 0; k < order.size(); k++) fprintf(f, "%s%s", k ? ";" : "", names[order[k]].c_str());
         if (names.empty()) { fprintf(f, "\n"); break; }
         size_t pick = rng() % names.size();
         fprintf(f, "\t%s\n", names[pick].c_str());
         pos = pos.succ(mvs[pick]);
      }
   }
   fclose(f);
}

int main(int argc, char * argv[]) {
   bit::init();
   hash::init();
   pos::init();
   var::Variant = var::Frisian;
   bit::init();
   pos::init();
   ml::rand_init();
   if (argc > 1 && std::string(argv[1]) == "walk") {
      walk(atoi(argv[2]), (unsigned)atoi(argv[3]), argv[4]);
      return 0;
   }
   int maxd = argc > 1 ? atoi(argv[1]) : 4;
   for (int d = 1; d <= maxd; d++) printf("N=12 depth %d  nodes %llu\n", d, perft(pos::Start, d));
   return 0;
}
