
#ifndef BIT_HPP
#define BIT_HPP

// includes

#include "common.hpp"
#include "libmy.hpp"

namespace bit {

// constants

// legal squares: the 72 dark squares of the 12x12 board, in the 77-slot layout
const Bit Squares {square_bits()};

// squares whose column lies in [lo, hi]: used to mask sideways (two-cell) steps
// that would otherwise wrap into the next row (see common.cpp)
constexpr u128 cols_bits (int lo, int hi) {
   u128 m = 0;
   for (int rk = 0; rk < 12; rk++) {
      for (int fl = lo; fl <= hi; fl++) {
         if (((rk + fl) & 1) != 0) m |= u128(1) << ((13 * rk) / 2 + fl / 2);
      }
   }
   return m;
}

// squares whose row lies in [lo, hi]
constexpr u128 rows_bits (int lo, int hi) {
   u128 m = 0;
   for (int rk = lo; rk <= hi; rk++) {
      for (int fl = 0; fl < 12; fl++) {
         if (((rk + fl) & 1) != 0) m |= u128(1) << ((13 * rk) / 2 + fl / 2);
      }
   }
   return m;
}

// a source square s can step two cells to the right (K1 = +1) or left (-K1) and
// step four cells (K2 = +2) when its column allows it:
const Bit Right_K1 {cols_bits(0, 9)};  // c + 2 <= 11
const Bit Left_K1  {cols_bits(2, 11)}; // c - 2 >= 0
const Bit Right_K2 {cols_bits(0, 7)};  // c + 4 <= 11
const Bit Left_K2  {cols_bits(4, 11)}; // c - 4 >= 0



// the 72 squares form 12 rows of 6 in the layout; the rank masks come from bit::rank()

// functions

void init ();

inline Bit rows (int lo, int hi) { return Bit(rows_bits(lo, hi)); }

inline bool is_ok (Bit b) { return (u128(b) & ~u128(Squares)) == 0; }

inline Bit bit (Square sq) { return Bit(u128(1) << sq); }

inline bool has (Bit b, Square sq) { return (b & bit(sq)) != 0; }
inline int  bit (Bit b, Square sq) { return int((u128(b) >> sq) & 1); }

inline bool is_incl (Bit b0, Bit b1) { return (u128(b0) & ~u128(b1)) == 0; }

inline void set   (Bit & b, Square sq) { b |=  bit(sq); }
inline void clear (Bit & b, Square sq) { b &= ~bit(sq); }

inline Bit add    (Bit b, Square sq) { assert(!has(b, sq)); return b ^ bit(sq); }
inline Bit remove (Bit b, Square sq) { assert( has(b, sq)); return b ^ bit(sq); }

inline Square first (Bit b) { assert(u128(b) != 0); return Square(ml::bit_first(u128(b))); }
inline Bit    rest  (Bit b) { assert(u128(b) != 0); return Bit(u128(b) & (u128(b) - 1)); }
inline int    count (Bit b) { return ml::bit_count(u128(b)); }

Bit file (int fl);
Bit rank (int rk);
Bit rank (int rk, Side sd);

Bit capture_mask (Square from, Square to);
Bit beyond       (Square from, Square to);
Inc line_inc     (Square from, Square to);

Bit man_moves     (Square from);
Bit man_captures  (Square from);
Bit king_captures (Square from);

Bit king_moves    (Square from, Bit empty);
Bit king_captures (Square from, Bit empty);
Bit attack        (Square from, Bit tos, Bit empty);

} // namespace bit

#endif // !defined BIT_HPP

