/** @file SuitRun.h
 *  @brief How likely a plain-suit card led now goes through (lesson K9 „Läuft die Farbe?“): the cards the player
 *         cannot see are dealt at random many times, fitting what is known, and counted.
 *
 *  Known are the own hand, the cards played and the groups the other players have shown to be out of (they did
 *  not follow, TSR 5.2.2). Each deal gives the unseen cards to the three others, uniformly among all deals that fit.
 *  The card goes through in a deal when each of the three others still holds a card of its suit and none of them a
 *  higher one. Simplifications (the lesson says so): who has none of the suit trumps (TSR 5.2.3 also lets him throw
 *  a card of another suit), and who holds a higher card plays it. A card equal to the led one loses to it
 *  (TSR 5.3.3). Normal game only.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Rules.h"

#include <array>
#include <cstdint>
#include <vector>

namespace trainer
{

/** What the player knows when he leads a plain-suit card. */
struct SuitRunQueryT
{
    doko::RulesT                                                m_rules;         ///< the deck (the nines)
    std::vector<doko::Card>                                     m_own;           ///< the own cards now, the led one included
    std::vector<doko::Card>                                     m_played;        ///< all cards played so far
    std::array<int, 3>                                          m_handSizes = {}; ///< the cards seats 1 to 3 hold now
    std::array<std::array<bool, doko::TrumpGroup + 1>, 3>       m_voids     = {}; ///< seats 1 to 3: shown out of a group
    doko::Card                                                  m_card;          ///< the card led, a plain-suit card
};

/** What the deals gave. */
struct SuitRunT
{
    double m_chance  = 0.0; ///< the share of deals in which the card goes through
    int    m_deals   = 0;   ///< deals made (0: no deal fits what is known)
    int    m_through = 0;   ///< deals in which it went through
    int    m_suit    = 0;   ///< the cards of the suit in the deck
    int    m_out     = 0;   ///< cards of the suit the others hold
    int    m_higher  = 0;   ///< cards of the suit higher than the led one that the others hold
};

/** @brief Deals the unseen cards at random and counts how often the led card goes through.
 *  @param[in] query what is known
 *  @param[in] deals how many deals
 *  @param[in] seed the random numbers; the same seed gives the same result
 *  @return the outcome
 */
SuitRunT suitRunChance( const SuitRunQueryT &query, int deals, std::uint64_t seed );

/** @brief The same chance computed exactly (a check for the dealing; all fitting deals equally likely).
 *  @param[in] query what is known
 *  @return the chance, 0 when no deal fits
 */
double suitRunExact( const SuitRunQueryT &query );

} // namespace trainer
