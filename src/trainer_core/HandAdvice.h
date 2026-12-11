/** @file HandAdvice.h
 *  @brief What a hand from the real table is worth: its pattern, the expected game points of announcing or not, and
 *         the best solo if one pays (the screen „Blatt eingeben“), and the rollout of a wedding for the lesson S7.
 *
 *  All numbers come from playing the hand out many times against the bots of this app: the other cards are dealt at
 *  random (doko::rollout, doko::rolloutSolo, rolloutWedding). Rules after the TSR: announcements 6.2.2 and 6.3.4,
 *  solos 2.3.5 to 2.3.7 and 7.2.4, the wedding 4.4.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Card.h"
#include "doko_core/Rules.h"

#include <cstdint>
#include <vector>

namespace trainer
{

/** What a hand is worth. */
struct HandAdviceT
{
    int             m_trumps  = 0;                       ///< trumps in a normal game
    int             m_high    = 0;                       ///< Dullen, Kreuz- and Pik-Damen (the big six)
    int             m_aces    = 0;                       ///< plain aces
    int             m_missing = 0;                       ///< plain suits the hand has none of
    bool            m_wedding = false;                   ///< both Kreuz-Damen: Hochzeit (4.4)
    double          m_evPass  = 0.0;                     ///< normal game: nothing announced (wedding: Hochzeit)
    double          m_evCall  = 0.0;                     ///< normal game: Re or Kontra now
    double          m_evNo90  = 0.0;                     ///< normal game: and keine 90 (wedding: stille Hochzeit)
    bool            m_hasSolo = false;                   ///< a solo was played out (enough trumps for one)
    doko::GameTypeE m_solo    = doko::GameTypeE::NORMAL; ///< the best solo
    double          m_evSolo  = 0.0;                     ///< its average score
};

/** @brief Whether a solo is worth playing out for a hand, as doko::bestSolo asks: at least half the hand trumps (aces
 *         and tens for the Fleischloser).
 *  @param[in] hand the hand
 *  @param[in] kind the solo
 *  @return true when it has a chance
 */
bool soloWorthTrying( const std::vector<doko::Card> &hand, doko::GameTypeE kind );

/** @brief What a wedding brings (TSR 4.4): the other hands dealt at random, the game played by the bots, announced
 *         (4.4.3) or silent (4.4.5, scored as a solo).
 *  @param[in] rules the settings
 *  @param[in] hand the hand with both Kreuz-Damen (seat 0)
 *  @param[in] leader who leads to the first trick
 *  @param[in] silent a stille Hochzeit instead of an announced one
 *  @param[in] games how many deals
 *  @param[in] seed the random numbers; the same seed gives the same deals
 *  @return the average score of seat 0
 */
double rolloutWedding( const doko::RulesT &rules, const std::vector<doko::Card> &hand, int leader, bool silent,
                       int games, std::uint64_t seed );

/** @brief Judges a hand before the game, from seat 0 with a given lead.
 *  @param[in] rules the settings (the deck)
 *  @param[in] hand the hand, as many cards as the rules deal
 *  @param[in] leader who leads to the first trick, 0 to 3
 *  @param[in] deals the deals per option
 *  @param[in] seed the random numbers
 *  @return the advice
 *  @pre the hand is a possible hand of the deck (each card at most twice, the right number)
 */
HandAdviceT adviseHand( const doko::RulesT &rules, const std::vector<doko::Card> &hand, int leader, int deals,
                        std::uint64_t seed );

} // namespace trainer
