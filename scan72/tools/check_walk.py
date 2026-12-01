import sys
sys.path.insert(0, "../../frisian12")
import frisian_ref as ref

games = 0; plies = 0; bad = 0; kings_seen = 0; restricted = 0
pos = None
for line in open(sys.argv[1]):
    line = line.rstrip('\n')
    if line == 'G':
        pos = ref.start_position(12); games += 1; continue
    tag, *rest = line.split('\t')
    scan_moves = rest[0]
    chosen = rest[1] if len(rest) > 1 else None
    ref_moves = ';'.join(ref.canonical_moves(pos))
    if ref_moves != scan_moves:
        bad += 1
        if bad <= 5:
            print('MISMATCH game', games, 'ply', plies)
            print('  scan:', scan_moves)
            print('  ref :', ref_moves)
        break
    plies += 1
    if any(p[1] == 'k' for p in pos.board.values()): kings_seen += 1
    if pos.streak.get(pos.side) and pos.streak[pos.side][1] >= 3: restricted += 1
    if chosen is None: continue
    for m in ref.legal_moves(pos):
        if ref.canonical_move(pos, m) == chosen:
            pos = ref.apply_move(pos, m); break
    else:
        print('chosen move not legal in reference:', chosen); bad += 1; break
print('games %d plies %d mismatches %d positions_with_kings %d restricted_positions %d' % (games, plies, bad, kings_seen, restricted))
