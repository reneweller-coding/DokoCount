/** @file Rollout.h
 *  @brief The rollout (Durchspieler, PLAN 4b): the cards a player cannot see are dealt at random many times, and
 *         the bots play each deal to the end. The outcomes tell what a hand is worth against these bots.
 *
 *  A deal keeps what is known: the player's own hand, the cards already played, and the suits a player has shown
 *  to be out of (he did not follow). Each deal is played three ways for the player: without an announcement, with
 *  Re or Kontra now, and with Re or Kontra plus "keine 90" now (where the rules still allow them).
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Game.h"

#include <vector>

namespace doko
{

/** What the rollouts of a position gave. */
struct RolloutT
{
    int              m_games      = 0;   ///< deals played
    double           m_tricks     = 0.0; ///< the player's own tricks on average (all tricks, also those already made)
    double           m_win        = 0.0; ///< the share of games his party won (without announcing)
    double           m_evPass     = 0.0; ///< his average score without an announcement of his
    double           m_evCall     = 0.0; ///< with Re or Kontra now
    double           m_evNo90     = 0.0; ///< with Re or Kontra and keine 90 now
    bool             m_callLegal  = false; ///< Re or Kontra may still be said
    bool             m_no90Legal  = false; ///< keine 90 may still be said (together with Re or Kontra)
    std::vector<int> m_trickCount;         ///< how often the player made 0, 1, 2 ... tricks
};

/** @brief Plays a position out many times.
 *  @param[in] state the game so far (a normal game: no wedding, no solo)
 *  @param[in] seat the player whose view counts, 0 to 3
 *  @param[in] games how many deals
 *  @param[in] seed the random numbers; the same seed gives the same result
 *  @return the outcomes
 */
RolloutT rollout( const Game &state, int seat, int games, std::uint64_t seed );

} // namespace doko
