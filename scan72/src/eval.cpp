// Evaluation for the 72-square port: material only (no pattern weights and no net yet).
// Men are worth 100 and kings 199 (a king is a little less than two men, as in the rules).
// Score is from the side to move.

#include "eval.hpp"

#include "bit.hpp"
#include "common.hpp"
#include "pos.hpp"
#include "score.hpp"

void eval_init() {
}

Score eval(const Pos & pos) {

   int men   = bit::count(pos.man(pos.turn()))  - bit::count(pos.man(side_opp(pos.turn())));
   int kings = bit::count(pos.king(pos.turn())) - bit::count(pos.king(side_opp(pos.turn())));

   return Score(100 * men + 199 * kings);
}
