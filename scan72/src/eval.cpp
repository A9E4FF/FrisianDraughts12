// Evaluation for the 72-square port.
//
// If data/eval_frisian12.net exists it is used (summed-vector network, see nnet.hpp);
// otherwise the evaluation is material only (men 100, kings 199).  Score is for the side to move.

#include <cmath>
#include <iostream>
#include <string>

#include "bit.hpp"
#include "common.hpp"
#include "eval.hpp"
#include "libmy.hpp"
#include "nnet.hpp"
#include "pos.hpp"
#include "score.hpp"
#include "var.hpp"

static nn::Net * G_Net {nullptr};

void eval_init() {

   nn::init();

   std::string file_name = std::string("data/eval") + var::variant_name() + "12.net";

   nn::Net * net = nn::net_new();

   std::string error;
   if (nn::net_load(*net, file_name, error)) {
      G_Net = net;
      std::cout << "init eval: network " << file_name << std::endl;
   } else {
      delete net;
      G_Net = nullptr;
      std::cout << "init eval: material only (" << error << ")" << std::endl;
   }
}

Score eval(const Pos & pos) {

   if (G_Net == nullptr) {
      int men   = bit::count(pos.man(pos.turn()))  - bit::count(pos.man(side_opp(pos.turn())));
      int kings = bit::count(pos.king(pos.turn())) - bit::count(pos.king(side_opp(pos.turn())));
      return Score(100 * men + 199 * kings);
   }

   nn::RawPos p;
   p.wm = u128(pos.wm());
   p.bm = u128(pos.bm());
   p.wk = u128(pos.wk());
   p.bk = u128(pos.bk());
   p.turn = (pos.turn() == White) ? 0 : 1;
   p.count[0] = pos.count(White);
   p.count[1] = pos.count(Black);

   nn::Features f;
   nn::extract(p, f);

   float men = G_Net->forward(f);

   int sc = int(std::lround(men * 100.0f)); // 100 = one man; already for the side to move
   return score::clamp(Score(sc));
}
