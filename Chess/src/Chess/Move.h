#pragma once

#include <ostream>
#include <string_view>
#include <cstdint>

#include "ChessException.h"

enum Colour : uint8_t {
    White, Black,

    ColourCount = 2
};

enum PieceType : uint8_t {
    Pawn,
    Knight,
    Bishop,
    Rook,
    Queen,
    King,

    PieceTypeCount = 6
};

enum Piece : uint8_t {
    WhitePawn,
    WhiteKnight,
    WhiteBishop,
    WhiteRook,
    WhiteQueen,
    WhiteKing,
    BlackPawn = 8,
    BlackKnight,
    BlackBishop,
    BlackRook,
    BlackQueen,
    BlackKing,

    None,  // Used in board for empty square
    //PieceCount = 13,
};

// ORed with Colour enum to get the index to the m_CastlingRights array in the Board class
enum CastleSide : uint64_t {
    KingSide = 0b00,
    QueenSide = 0b10,

    NO_CASTLE = 0xFFFFFFFFFFFFFFFF,
};

// Returns the PieceType of the given Piece
constexpr inline PieceType GetPieceType(Piece p) { return (PieceType)(p & 0b0111); }

// Returns the Colour of the given Piece
constexpr inline Colour GetColour(Piece p) { return (Colour)((p & 0b1000) >> 3); }

// Returns the opposite colour
constexpr inline Colour OppositeColour(Colour c) { return (Colour)(1 - c); }

// Returns the Piece of the given PieceType and Colour
constexpr inline Piece TypeAndColour(PieceType t, Colour c) { return (Piece)(t | (c << 3)); }

inline char PieceToChar(Piece p) {
    constexpr static char s_PieceToChar[] = "PNBRQK  pnbrqk";

    return s_PieceToChar[p];
}

inline char PieceTypeToChar(PieceType t) {
    constexpr static char s_PieceTypeToChar[] = "PNBRQK";

    return s_PieceTypeToChar[t];
}

inline PieceType CharToPieceType(char piece) {
    switch ((char)std::tolower(piece)) {
        case 'p': return Pawn;
        case 'n': return Knight;
        case 'b': return Bishop;
        case 'r': return Rook;
        case 'q': return Queen;
        case 'k': return King;
        default: throw InvalidPieceTypeException();
    }
}

// Uses this format: https://www.chessprogramming.org/Square_Mapping_Considerations#LittleEndianRankFileMapping
// Increases from left to right
using Square = uint8_t;

enum SquareValues : Square {
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    SQUARE_MAX = 64, INVALID_SQUARE = 64
};


/**
 * @brief Converts a file and rank into a square index.
 * 
 * This function takes a file (column) and rank (row) from a chessboard and 
 * converts them into a single square index. The file is expected to be a 
 * character from 'a' to 'h', and the rank is expected to be a character 
 * from '1' to '8'.
 * 
 * @param file The file (column) of the square, represented as a character from 'a' to 'h'.
 * @param rank The rank (row) of the square, represented as a character from '1' to '8'.
 * @return Square The index of the square, calculated as (rank - 1) * 8 + (file - 'a').
 */
inline constexpr Square ToSquare(char file, char rank) {
    Square x = file - 'a';  // ASSERT(x < 8)
    Square y = (rank - 1) - '0';  // ASSERT(x < 8)
    return y * 8 + x;
}

// Returns the rank number of 's'. Extracts row number by Bitwise AND which results in a bitrow that has only 4,5 or 6. bit set.
//These are the bit corresponding to the row because 0000 to 0111 are 0 to 7 so base row (8 fields). but once its 1000 its a new row.
//after another row its 10000, then 11000 up to 111000 so first three bit stand for the column and following 3 bit for row.
//NOTE: This is used instead of Division and Modulo because its probably significantly faster.
inline constexpr Square RankOf(Square s) { return (s & 0b00111000) >> 3; }//Row
// Returns the file number of 's' view above. 
inline constexpr Square FileOf(Square s) { return s & 0b00000111; } //Column

inline constexpr Square FlipPerspective(Square s, Colour c) { return s ^ (c * 0b00111000); }

/**
 * @brief Converts an algebraic notation string to a square index.
 * 
 * This function takes a string in algebraic notation (e.g., "e4", "a1") and converts 
 * it to the corresponding square index. The input must be a valid 2-character 
 * algebraic notation with the first character being a file ('a' to 'h') and the 
 * second character being a rank ('1' to '8').
 * 
 * @param algebraic The algebraic notation string (e.g., "e4", "a1").
 * @return Square The converted square index, or INVALID_SQUARE if the input is invalid.
 */
inline Square SquareFromAlgebraic(const std::string& algebraic) {
    if (algebraic.length() != 2) {
        return INVALID_SQUARE;
    }
    
    char file = algebraic[0];
    char rank = algebraic[1];
    
    // Validate file and rank
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
        return INVALID_SQUARE;
    }
    
    return ToSquare(file, rank);
}

struct LongAlgebraicMove {
    Square SourceSquare = 0;
    Square DestinationSquare = 0;
    PieceType Promotion = Pawn;

    LongAlgebraicMove() = default;

    LongAlgebraicMove(Square a, Square b, PieceType promotion = Pawn)
		: SourceSquare(a), DestinationSquare(b), Promotion(promotion) {}

    LongAlgebraicMove(std::string_view longAlgebraic) {
        if (longAlgebraic.size() == 4) {
            SourceSquare = ToSquare(longAlgebraic[0], longAlgebraic[1]);
            DestinationSquare = ToSquare(longAlgebraic[2], longAlgebraic[3]);
        } else if (longAlgebraic.size() == 5) {
            SourceSquare = ToSquare(longAlgebraic[0], longAlgebraic[1]);
            DestinationSquare = ToSquare(longAlgebraic[2], longAlgebraic[3]);
            Promotion = CharToPieceType(longAlgebraic[4]);
        } else {
            throw InvalidLongAlgebraicMoveException(std::string{ longAlgebraic });
        }
    }

    std::string ToString() noexcept;
};

inline std::ostream& operator<<(std::ostream& os, LongAlgebraicMove m) {
    os << m.ToString();
    return os;
}

using MoveFlags = uint16_t;

namespace MoveFlag {
    enum : uint16_t {
        // To check for promotion, & with 0b111
        IsPromoting   = 0b111,
        // These numbers match the PieceType enum
        PromoteKnight = 0b001,
        PromoteBishop = 0b010,
        PromoteRook   = 0b011,
        PromoteQueen  = 0b100,

        CastleKingSide = 1 << 3,
        CastleQueenSide = 1 << 4,

        Capture = 1 << 5,
        Check = 1 << 6,
        Checkmate = 1 << 7,
        Stalemate = 1 << 8, 
    };
}

enum : uint8_t {
    SpecifyFile = 1 << 7,
    SpecifyRank = 1 << 6,
    SpecifyFileAndRank = 0b11 << 6,

    RemoveSpecifierFlag = 0b00111111,
};

struct AlgebraicMove {
    PieceType MovingPiece = Pawn;
    Square Destination = 0;
    
    // The specific rank or file the piece is from (in case there are 2) ex. Nbd7
    // If the file is needed, | it with 1 << 7
    // If the rank is needed, | it with 1 << 6
    // If both are needed (very rare), | it with 0b11 << 6
    Square Specifier = 0;

    // Other information like check(mate), captures, castling, and promotion
    MoveFlags Flags = 0;

    AlgebraicMove(PieceType movingPiece, Square destination, Square specifier, MoveFlags flags)
	    : MovingPiece(movingPiece), Destination(destination), Specifier(specifier), Flags(flags) {}
    
    AlgebraicMove(const std::string& str);

    std::string ToString() noexcept;
};

inline std::ostream& operator<<(std::ostream& os, AlgebraicMove m) {
    os << m.ToString();
    return os;
}

// Simple Move structure used for network communication
struct Move {
    Square start;
    Square destination;
    PieceType promotion;
    
    Move() : start(INVALID_SQUARE), destination(INVALID_SQUARE), promotion(Queen) {}
    
    Move(Square s, Square d, PieceType p = Queen) 
        : start(s), destination(d), promotion(p) {}
    
    std::string ToString() const {
        std::string result;
        
        // Convert start square
        result += 'a' + FileOf(start);
        result += '1' + RankOf(start);
        
        // Convert destination square
        result += 'a' + FileOf(destination);
        result += '1' + RankOf(destination);
        
        // Add promotion piece if needed
        if (promotion != Queen) {
            switch (promotion) {
                case Knight: result += 'n'; break;
                case Bishop: result += 'b'; break;
                case Rook:   result += 'r'; break;
                case Queen:  result += 'q'; break;
                default: break;
            }
        }
        
        return result;
    }
};
