#pragma once

#include "ChessRules.h"
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace chess {

struct PgnTags {
    std::string event="Poker3D Chess";
    std::string site="Poker3D";
    std::string date="????.??.??";
    std::string round="?";
    std::string white="?";
    std::string black="?";
};

inline std::string pgnResult(Outcome outcome) {
    switch(outcome) {
    case Outcome::Ongoing: return "*";
    case Outcome::WhiteWins: return "1-0";
    case Outcome::BlackWins: return "0-1";
    default: return "1/2-1/2";
    }
}

namespace pgn_detail {
inline Piece kind(int value) {return static_cast<Piece>(value<0?-value:value);}
inline int cell(const Position& p,int sq) {return p.board[static_cast<std::size_t>(sq)];}
inline char file(int sq) {return static_cast<char>('a'+sq%8);}
inline char rank(int sq) {return static_cast<char>('1'+sq/8);}
inline char letter(Piece p) {
    constexpr std::array<char,7> symbols{'?','?','N','B','R','Q','K'};
    return symbols[static_cast<std::size_t>(p)];
}
inline std::string escapedTag(std::string_view value) {
    if(value.empty()) return "?";
    std::string result;
    for(const unsigned char c:value) {
        if(c=='"' || c=='\\') result.push_back('\\');
        if(c<32 || c==127) result.push_back(' ');
        else result.push_back(static_cast<char>(c));
    }
    return result;
}

// Only called after the requested move was accepted by Position::play.
inline std::string legalSan(const Position& before,const Position& after,Move move) {
    const int moving=cell(before,move.from);
    const Piece type=kind(moving);
    std::string result;
    const bool shortCastle=type==Piece::King && move.to==move.from+2;
    const bool longCastle=type==Piece::King && move.to==move.from-2;
    if(shortCastle || longCastle) {
        result=shortCastle?"O-O":"O-O-O";
    } else {
        const bool capture=cell(before,move.to)!=0 ||
                           (type==Piece::Pawn && file(move.to)!=file(move.from));
        if(type==Piece::Pawn) {
            if(capture) result.push_back(file(move.from));
        } else {
            result.push_back(letter(type));
            bool ambiguous=false,sameFile=false,sameRank=false;
            for(int sq=0;sq<64;++sq) {
                if(sq==move.from || cell(before,sq)!=moving) continue;
                const auto legal=before.legalMovesFrom(sq);
                if(std::none_of(legal.begin(),legal.end(),[&](Move m){return m.to==move.to;}))
                    continue;
                ambiguous=true;
                sameFile|=file(sq)==file(move.from);
                sameRank|=rank(sq)==rank(move.from);
            }
            if(ambiguous) {
                if(!sameFile || sameRank) result.push_back(file(move.from));
                if(sameFile) result.push_back(rank(move.from));
            }
        }
        if(capture) result.push_back('x');
        result.push_back(file(move.to));
        result.push_back(rank(move.to));
        if(type==Piece::Pawn && (rank(move.to)=='8' || rank(move.to)=='1')) {
            result.push_back('=');
            result.push_back(letter(kind(cell(after,move.to))));
        }
    }
    if(after.inCheck(after.whiteToMove)) {
        const auto resultOfMove=after.outcome();
        result.push_back(resultOfMove==Outcome::WhiteWins || resultOfMove==Outcome::BlackWins?'#':'+');
    }
    return result;
}
} // namespace pgn_detail

inline std::optional<std::string> san(const Position& before, Move move) {
    Position after=before;
    if(!after.play(move)) return std::nullopt;
    return pgn_detail::legalSan(before,after,move);
}

// The optional adjudication is for resignation/agreed draw before a natural
// rules outcome. A contradictory adjudication is rejected at natural game end.
inline std::optional<std::string> makePgn(std::span<const Move> moves,const PgnTags& tags={},
                                         std::optional<Outcome> adjudicated=std::nullopt) {
    Position position;
    std::vector<std::string> tokens;
    for(std::size_t i=0;i<moves.size();++i) {
        Position after=position;
        if(!after.play(moves[i])) return std::nullopt;
        if(i%2==0) tokens.push_back(std::to_string(i/2+1)+".");
        tokens.push_back(pgn_detail::legalSan(position,after,moves[i]));
        position=std::move(after);
    }
    const auto natural=position.outcome();
    if(adjudicated && natural!=Outcome::Ongoing && pgnResult(*adjudicated)!=pgnResult(natural))
        return std::nullopt;
    const auto result=pgnResult(adjudicated.value_or(natural));
    std::string output;
    const auto tag=[&](std::string_view name,const std::string& value) {
        output+="[";
        output+=name;
        output+=" \""+pgn_detail::escapedTag(value)+"\"]\n";
    };
    tag("Event",tags.event);
    tag("Site",tags.site);
    tag("Date",tags.date);
    tag("Round",tags.round);
    tag("White",tags.white);
    tag("Black",tags.black);
    tag("Result",result);
    output+='\n';
    tokens.push_back(result);
    std::size_t column=0;
    for(const auto& token:tokens) {
        if(column) {
            if(column+1+token.size()>79) {
                output+='\n';
                column=0;
            } else {
                output+=' ';
                ++column;
            }
        }
        output+=token;
        column+=token.size();
    }
    output+="\n\n";
    return output;
}
} // namespace chess
