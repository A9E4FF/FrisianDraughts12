// Opening book: not available for the 72-square port (book_frisian is a 10x10 book).

#include "book.hpp"

namespace book {

void init () {}

bool probe (const Pos &, Score, Move &, Score &) { return false; }

} // namespace book
