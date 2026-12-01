// Evaluation: summed-vector network (see nnet.hpp).  Replaces Scan's pattern evaluation.

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "common.hpp"
#include "eval.hpp"
#include "libmy.hpp"
#include "nnet.hpp"
#include "pos.hpp"
#include "score.hpp"
#include "var.hpp"

static nn::Net * G_Net {nullptr};

void eval_init() {

   std::cout << "init eval" << std::endl;

   nn::init();

   std::string file_name = std::string("data/eval") + var::variant_name() + ".net";

   G_Net = nn::net_new();

   std::string error;
   if (!nn::net_load(*G_Net, file_name, error)) {
      std::cerr << error << std::endl;
      std::exit(EXIT_FAILURE);
   }
}

Score eval(const Pos & pos) {

   nn::RawPos p;
   p.wm = uint64(pos.wm());
   p.bm = uint64(pos.bm());
   p.wk = uint64(pos.wk());
   p.bk = uint64(pos.bk());
   p.turn = (pos.turn() == White) ? 0 : 1;
   p.count[0] = pos.count(White);
   p.count[1] = pos.count(Black);

   nn::Features f;
   nn::extract(p, f);

   float men = G_Net->forward(f);

   int sc = int(std::lround(men * 100.0f)); // 100 = one man; already for the side to move
   return score::clamp(Score(sc));
}
