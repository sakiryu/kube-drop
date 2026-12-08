#pragma once

#include "Engine.h"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <initializer_list>
#include <memory>
#include <utility>

namespace KubeDrop::TestHelpers {

inline Engine::PieceGenerator constantPiece(PieceType type)
{
    return [type]() { return type; };
}

inline Engine::PieceGenerator pieceQueueGenerator(std::deque<PieceType> sequence,
                                                  PieceType fallback = PieceType::O)
{
    auto queue = std::make_shared<std::deque<PieceType>>(std::move(sequence));
    return [queue, fallback]() {
        if (queue->empty()) {
            return fallback;
        }
        const PieceType next = queue->front();
        queue->pop_front();
        return next;
    };
}

inline Engine::PieceGenerator scriptedPieces(std::initializer_list<PieceType> sequence,
                                             PieceType fallback = PieceType::O)
{
    return pieceQueueGenerator(std::deque<PieceType>(sequence), fallback);
}

inline Engine::PieceGenerator scriptedPiecesWithLeadingOs(std::size_t leadingOs,
                                                          std::initializer_list<PieceType> suffix,
                                                          PieceType fallback = PieceType::O)
{
    std::deque<PieceType> sequence(leadingOs, PieceType::O);
    sequence.insert(sequence.end(), suffix.begin(), suffix.end());
    return pieceQueueGenerator(std::move(sequence), fallback);
}

inline void dropAtColumn(Engine &engine, int leftCol, int cwRotations = 0)
{
    for (int i = 0; i < cwRotations; ++i) {
        engine.rotateClockwise();
    }
    const ShapeCells shape = pieceShape(engine.activePiece().type, engine.activePiece().rotation);
    const int minLocalX = std::ranges::min(shape, {}, &CellOffset::x).x;
    const int targetX = leftCol - minLocalX;
    while (engine.activePiece().x > targetX && engine.moveLeft()) {
    }
    while (engine.activePiece().x < targetX && engine.moveRight()) {
    }
    engine.hardDrop();
}

inline void dropDoubleWithO(Engine &engine)
{
    // Five O-pieces (2 columns each) fill rows 18 and 19 across columns 0..9.
    for (int col : {0, 2, 4, 6, 8}) {
        dropAtColumn(engine, col);
    }
}

inline std::deque<PieceType> makePulseCascadeSequence(std::size_t shelfLayers,
                                                      std::size_t extraOverhangOs,
                                                      PieceType active = PieceType::T)
{
    // 5 O's charge Pulse via a Double, 4*shelfLayers O's fill cols 0..7, L(rot 2) creates
    // overhang gaps at cols 8..9, extraOverhangOs stack above it, followed by active.
    std::deque<PieceType> sequence(5 + 4 * shelfLayers, PieceType::O);
    sequence.push_back(PieceType::L);
    sequence.insert(sequence.end(), extraOverhangOs, PieceType::O);
    sequence.push_back(active);
    return sequence;
}

inline void dropPulseShelfAndOverhang(Engine &engine, std::size_t shelfLayers,
                                      std::size_t extraOverhangOs)
{
    for (std::size_t layer = 0; layer < shelfLayers; ++layer) {
        for (int col : {0, 2, 4, 6}) {
            dropAtColumn(engine, col);
        }
    }
    dropAtColumn(engine, 7, 2); // L rot 2 overhang leaving gaps at cols 8..9 below
    for (std::size_t i = 0; i < extraOverhangOs; ++i) {
        dropAtColumn(engine, 8);
    }
}

} // namespace KubeDrop::TestHelpers
