/** @file Crib.h
 *  @brief The Spickzettel (Zählhilfe) of the free game: what a player could have counted so far from the cards
 *         played and the own hand, and nothing else.
 *
 *  A learning aid: the high trumps still in the other hands, the trumps played and left, per plain suit the cards
 *  still out and who has shown to be out of it (TSR 5.2.2, 5.2.3: who does not follow suit has none). It follows the
 *  game's rules: the deck with or without nines, the trumps of the kind of game (doko::trumpOrder), the Schweine
 *  once they are in force.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Game.h"

#include <array>
#include <vector>

namespace trainer
{

/** One line of high trumps on the Spickzettel: one kind of card, or the Buben counted together. */
struct CribTrumpT
{
    doko::Card m_card;          ///< the card (for the Buben together: the Kreuz-Bube)
    int        m_kinds = 1;     ///< how many kinds of card the line counts (4 for the Buben together)
    int        m_out   = 0;     ///< copies in the other players' hands
    int        m_own   = 0;     ///< copies in the own hand
    bool       m_swine = false; ///< the Karo-Asse as Schweine: the highest trumps
    bool       m_hyper = false; ///< the Karo-Könige as Hyperschweine: above the Schweine
};

/** The Spickzettel of one player at one moment of a game. */
struct CribT
{
    std::vector<CribTrumpT> m_high;             ///< the high trumps, the highest first; empty without trumps
    int                     m_trumps       = 0; ///< the trumps of the deck
    int                     m_trumpsPlayed = 0; ///< of them played (the running trick included)
    int                     m_trumpsOwn    = 0; ///< of them in the own hand
    int                     m_trumpsOut    = 0; ///< of them in the other players' hands
    std::array<int, doko::SuitCount> m_suit       = {}; ///< per suit the plain cards of the deck (0: all are trumps)
    std::array<int, doko::SuitCount> m_suitPlayed = {}; ///< of them played
    std::array<int, doko::SuitCount> m_suitOwn    = {}; ///< of them in the own hand
    std::array<int, doko::SuitCount> m_suitOut    = {}; ///< of them in the other players' hands
    /** Per player and group (the suits 0 to 3, doko::TrumpGroup for the trumps): the player did not follow a lead of
     *  that group and so has none of it left (in an Armut also: the poor player's trumps are all played). */
    std::array<std::array<bool, doko::SuitCount + 1>, doko::PlayerCount> m_void = {};
};

/** @brief The Spickzettel of a player: only from the cards played so far and the player's own hand.
 *  @param[in] game the game, running or over
 *  @param[in] seat the player who looks, 0 to 3
 *  @return what is out, played and shown
 */
CribT cribSheet( const doko::Game &game, int seat );

} // namespace trainer
