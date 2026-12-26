#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <vector>

namespace chess {

enum class Piece : std::int8_t {
    Empty, Pawn, Knight, Bishop, Rook, Queen, King
};
struct Move {
    int from = -1;
    int to = -1;
    Piece promotion = Piece::Queen;
};
enum class Outcome : std::uint8_t {
    Ongoing, WhiteWins, BlackWins, Stalemate, InsufficientMaterial,
    FiftyMove, ThreefoldRepetition
};

class Position {
public:
    // a1 = 0, h8 = 63. White pieces positive, black negative.
    std::array<std::int8_t, 64> board{};
    bool whiteToMove = true;
    Move lastMove{};
    static constexpr std::uint8_t WhiteShort = 1, WhiteLong = 2, BlackShort = 4, BlackLong = 8;
    std::uint8_t castling = WhiteShort | WhiteLong | BlackShort | BlackLong;
    int enPassant = -1;
    unsigned halfmoveClock = 0;

    Position() { reset(); }

    void reset() {
        constexpr std::array<std::int8_t, 8> back{4, 2, 3, 5, 6, 3, 2, 4};
        board.fill(0);
        for (std::size_t i = 0; i < 8; ++i) {
            board[i] = back[i];
            board[8+i] = 1;
            board[48+i] = -1;
            board[56+i] = static_cast<std::int8_t>(-back[i]);
        }
        whiteToMove = true;
        lastMove = {};
        castling = WhiteShort | WhiteLong | BlackShort | BlackLong;
        enPassant = -1;
        halfmoveClock = 0;
        resetHistory();
    }

    // Called by custom-position fixtures after assigning the public state.
    void resetHistory() {
        history_.clear();
        history_.push_back(repetitionKey());
    }

    int kingSquare(bool white) const {
        const auto king = encoded(Piece::King, white);
        const auto it = std::find(board.begin(), board.end(), king);
        return it == board.end() ? -1 : static_cast<int>(it - board.begin());
    }

    bool inCheck(bool white) const {
        const int square = kingSquare(white);
        return square < 0 || attacked(square, !white);
    }

    std::vector<Move> legalMovesFrom(int square) const {
        std::vector<Move> moves;
        if (valid(square) && own(at(square), whiteToMove))
            appendLegal(square, moves);
        return moves;
    }

    std::vector<Move> legalMoves() const {
        std::vector<Move> moves;
        moves.reserve(40);
        for (int square = 0; square < 64; ++square)
            if (own(at(square), whiteToMove))
                appendLegal(square, moves);
        return moves;
    }

    // No change on rejection. Non-promotion moves ignore Move::promotion.
    bool play(Move move) {
        if (!valid(move.from) || !valid(move.to) || outcome() != Outcome::Ongoing)
            return false;
        for (const Move legal : legalMovesFrom(move.from)) {
            if (legal.to != move.to || (isPromotion(legal) && legal.promotion != move.promotion))
                continue;
            apply(legal);
            if (halfmoveClock == 0)
                history_.clear();
            history_.push_back(repetitionKey());
            return true;
        }
        return false;
    }

    Outcome outcome() const {
        bool canMove = false;
        for (int square = 0; square < 64 && !canMove; ++square) {
            if (own(at(square), whiteToMove))
                canMove = !legalMovesFrom(square).empty();
        }
        if (!canMove)
            return !inCheck(whiteToMove) ? Outcome::Stalemate :
                (whiteToMove ? Outcome::BlackWins : Outcome::WhiteWins);
        if (insufficientMaterial())
            return Outcome::InsufficientMaterial;
        // Casual untimed tables automatically adjudicate these claimable draws.
        if (halfmoveClock >= 100)
            return Outcome::FiftyMove;
        if (std::count(history_.begin(), history_.end(), repetitionKey()) >= 3)
            return Outcome::ThreefoldRepetition;
        return Outcome::Ongoing;
    }

private:
    struct RepetitionKey {
        std::array<std::int8_t, 64> board;
        bool white;
        std::uint8_t castling;
        int ep;
        bool operator==(const RepetitionKey& rhs) const {
            return white == rhs.white && castling == rhs.castling && ep == rhs.ep && board == rhs.board;
        }
    };
    std::vector<RepetitionKey> history_;

    struct BareTag {};
    explicit Position(BareTag) {}

    static constexpr bool valid(int square) { return square >= 0 && square < 64; }
    static constexpr bool onBoard(int file, int rank) {
        return file >= 0 && file < 8 && rank >= 0 && rank < 8;
    }
    static constexpr int id(int file, int rank) { return 8*rank + file; }
    static constexpr int fileOf(int square) { return square % 8; }
    static constexpr int rankOf(int square) { return square / 8; }
    static constexpr int sign(bool white) { return white ? 1 : -1; }
    static constexpr bool own(int p, bool white) { return sign(white)*p > 0; }
    static constexpr Piece kind(int p) { return static_cast<Piece>(p < 0 ? -p : p); }
    static constexpr std::int8_t encoded(Piece p, bool white) {
        return static_cast<std::int8_t>(static_cast<int>(p) * sign(white));
    }
    std::int8_t at(int square) const { return board[static_cast<std::size_t>(square)]; }
    std::int8_t& at(int square) { return board[static_cast<std::size_t>(square)]; }

    inline static constexpr int knights[8][2]{
        {1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}
    };
    inline static constexpr int rays[8][2]{
        {1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}
    };

    bool attacked(int square, bool byWhite) const {
        const int file = fileOf(square), rank = rankOf(square);
        const int pawnRank = rank - sign(byWhite);
        for (const int dx : {-1, 1}) {
            if (onBoard(file+dx, pawnRank) && at(id(file+dx, pawnRank)) == encoded(Piece::Pawn, byWhite))
                return true;
        }
        for (const auto& offset : knights) {
            const int x = file + offset[0], y = rank + offset[1];
            if (onBoard(x, y) && at(id(x,y)) == encoded(Piece::Knight, byWhite))
                return true;
        }
        for (int i = 0; i < 8; ++i) {
            const auto& ray = rays[i];
            int step = 1;
            for (int x = file+ray[0], y = rank+ray[1]; onBoard(x,y); x += ray[0], y += ray[1], ++step) {
                const int p = at(id(x,y));
                if (p == 0)
                    continue;
                if (own(p, byWhite)) {
                    const Piece k = kind(p);
                    if (k == Piece::Queen || (k == Piece::King && step == 1) ||
                        (i < 4 && k == Piece::Rook) || (i >= 4 && k == Piece::Bishop))
                        return true;
                }
                break;
            }
        }
        return false;
    }

    bool isPromotion(Move move) const {
        return kind(at(move.from)) == Piece::Pawn && (rankOf(move.to) == 0 || rankOf(move.to) == 7);
    }

    void appendLegal(int from, std::vector<Move>& out) const {
        const bool white = whiteToMove;
        const Piece type = kind(at(from));
        const int file = fileOf(from), rank = rankOf(from);
        auto tryMove = [&](Move move) {
            Position next(BareTag{});
            next.board = board;
            next.whiteToMove = white;
            next.castling = castling;
            next.enPassant = enPassant;
            next.apply(move);
            if (!next.inCheck(white))
                out.push_back(move);
        };
        auto add = [&](int to) {
            const int target = at(to);
            if (own(target, white) || kind(target) == Piece::King)
                return;
            Move move{from, to};
            if (isPromotion(move)) {
                for (const Piece choice : {Piece::Queen, Piece::Rook, Piece::Bishop, Piece::Knight}) {
                    move.promotion = choice;
                    tryMove(move);
                }
            } else {
                tryMove(move);
            }
        };

        if (type == Piece::Pawn) {
            const int dy = sign(white), y = rank + dy;
            if (!onBoard(file,y))
                return;
            if (at(id(file,y)) == 0) {
                add(id(file,y));
                if (rank == (white ? 1 : 6) && at(id(file,y+dy)) == 0)
                    add(id(file,y+dy));
            }
            for (const int dx : {-1,1}) {
                if (!onBoard(file+dx,y))
                    continue;
                const int to = id(file+dx,y);
                if (own(at(to), !white) ||
                    (to == enPassant && at(to) == 0 && at(id(file+dx,rank)) == encoded(Piece::Pawn,!white)))
                    add(to);
            }
            return;
        }
        if (type == Piece::Knight) {
            for (const auto& offset : knights) {
                const int x = file + offset[0], y = rank + offset[1];
                if (onBoard(x,y))
                    add(id(x,y));
            }
            return;
        }

        const int first = type == Piece::Bishop ? 4 : 0;
        const int end = type == Piece::Rook ? 4 : 8;
        for (int i = first; i < end; ++i) {
            const auto& ray = rays[i];
            for (int x = file+ray[0], y = rank+ray[1]; onBoard(x,y); x += ray[0], y += ray[1]) {
                const int to = id(x,y);
                add(to);
                if (at(to) != 0 || type == Piece::King)
                    break;
            }
        }
        if (type != Piece::King || from != (white ? 4 : 60) || attacked(from,!white))
            return;
        const auto rook = encoded(Piece::Rook, white);
        auto throughSafe = [&](int through) {
            Position transit(BareTag{});
            transit.board = board;
            transit.at(through) = transit.at(from);
            transit.at(from) = 0;
            return !transit.attacked(through, !white);
        };
        if ((castling & (white ? WhiteShort : BlackShort)) != 0 &&
            at(from+1) == 0 && at(from+2) == 0 && at(from+3) == rook && throughSafe(from+1))
            add(from+2);
        if ((castling & (white ? WhiteLong : BlackLong)) != 0 &&
            at(from-1) == 0 && at(from-2) == 0 && at(from-3) == 0 && at(from-4) == rook && throughSafe(from-1))
            add(from-2);
    }

    void apply(Move move) {
        const bool white = whiteToMove;
        const auto moving = at(move.from);
        const auto captured = at(move.to);
        const Piece type = kind(moving);
        const bool promotion = isPromotion(move);
        const bool ep = type == Piece::Pawn && move.to == enPassant && captured == 0 &&
                        fileOf(move.from) != fileOf(move.to);
        if (ep)
            at(move.to - 8*sign(white)) = 0;
        if (type == Piece::King) {
            clearCastling(white ? WhiteShort | WhiteLong : BlackShort | BlackLong);
            if (move.to == move.from+2) {
                at(move.from+1) = at(move.from+3);
                at(move.from+3) = 0;
            } else if (move.to == move.from-2) {
                at(move.from-1) = at(move.from-4);
                at(move.from-4) = 0;
            }
        }
        if (type == Piece::Rook)
            clearRookRights(move.from, white);
        if (kind(captured) == Piece::Rook)
            clearRookRights(move.to, !white);
        at(move.to) = promotion ? encoded(move.promotion, white) : moving;
        at(move.from) = 0;
        enPassant = (type == Piece::Pawn && std::abs(move.to - move.from) == 16) ? (move.to + move.from)/2 : -1;
        if (type == Piece::Pawn || captured != 0 || ep)
            halfmoveClock = 0;
        else if (halfmoveClock < std::numeric_limits<unsigned>::max())
            ++halfmoveClock;
        lastMove = move;
        whiteToMove = !whiteToMove;
    }

    void clearCastling(std::uint8_t mask) {
        castling = static_cast<std::uint8_t>(castling & ~mask);
    }
    void clearRookRights(int square, bool white) {
        if (square == (white ? 0 : 56))
            clearCastling(white ? WhiteLong : BlackLong);
        else if (square == (white ? 7 : 63))
            clearCastling(white ? WhiteShort : BlackShort);
    }

    RepetitionKey repetitionKey() const {
        // An unavailable en-passant capture does not distinguish positions.
        int ep = -1;
        if (valid(enPassant)) {
            const int rank = rankOf(enPassant) - sign(whiteToMove);
            for (const int dx : {-1,1}) {
                const int file = fileOf(enPassant) + dx;
                if (!onBoard(file,rank) || at(id(file,rank)) != encoded(Piece::Pawn,whiteToMove))
                    continue;
                const auto legal = legalMovesFrom(id(file,rank));
                if (std::any_of(legal.begin(), legal.end(), [&](Move m) { return m.to == enPassant; })) {
                    ep = enPassant;
                    break;
                }
            }
        }
        return {board, whiteToMove, castling, ep};
    }

    bool insufficientMaterial() const {
        int minorCount = 0;
        int bishopColor = -1;
        bool bishopsOnly = true;
        for (int square = 0; square < 64; ++square) {
            const Piece p = kind(at(square));
            if (p == Piece::King || p == Piece::Empty)
                continue;
            if (p != Piece::Knight && p != Piece::Bishop)
                return false;
            ++minorCount;
            if (p == Piece::Knight) {
                bishopsOnly = false;
            } else {
                const int color = (fileOf(square)+rankOf(square))%2;
                if (bishopColor != -1 && color != bishopColor)
                    bishopsOnly = false;
                bishopColor = color;
            }
        }
        return minorCount <= 1 || bishopsOnly;
    }
};

}  // namespace chess
