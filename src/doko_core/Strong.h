/** @file Strong.h
 *  @brief The strong bot and the endgame solver.
 *
 *  The strong bot judges each allowed card by sampling: the cards it cannot see are dealt many times so that they
 *  fit everything known (shown voids, known parties), each card is played in each such world, and the rest of the
 *  game is played out by the simple bots or, for the last three tricks, solved exactly. It picks the card with the
 *  best average for its own party. This is the usual method of strong programs for trick games (perfect
 *  information Monte Carlo); against people its strength is not measured, only against the simple bots
 *  (tools/bot_match).
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Game.h"

#include <vector>

namespace doko
{

/** @brief Solves the rest of a game with all hands open (double dummy): the most points a party can make.
 *  @param[in] game the game; at most three tricks may be left, or it takes long
 *  @param[in] party the party whose points count
 *  @return the party's Augen at the end of the game, with best play by both sides
 */
int solveEndgame( const Game &game, PartyE party );

/** One allowed card and what it is worth to the player. */
struct CardValueT
{
    Card   m_card;          ///< the card
    double m_value  = 0.0;  ///< the average utility: game points times 40 plus the own party's Augen
    double m_points = 0.0;  ///< the average Augen of the own party at the end
    double m_score  = 0.0;  ///< the average game points of the player
};

/** @brief Judges every allowed card of the player to play, from what he can know.
 *  @param[in] game the game; the player is toPlay()
 *  @param[in] samples the worlds sampled
 *  @param[in] seed the random numbers
 *  @return one entry per different allowed card, best first
 */
std::vector<CardValueT> evaluateCards( const Game &game, int samples, std::uint64_t seed );

/** @brief The card the strong bot plays.
 *  @param[in] game the game; the bot is toPlay()
 *  @param[in] samples the worlds sampled per decision (about 30 is quick and strong)
 *  @param[in] seed the random numbers
 *  @return the card
 */
Card strongCard( const Game &game, int samples, std::uint64_t seed );

/** @brief Lets the strong bot to play announce Re/Kontra or keine 90 when a rollout says it pays.
 *  @param[in,out] game the game
 *  @param[in] seed the random numbers
 */
void strongCalls( Game &game, std::uint64_t seed );

/** @brief The best solo for a hand, if a solo pays more than the normal game (rollouts against the simple bots).
 *  @param[in] rules the settings
 *  @param[in] hand the hand
 *  @param[in] seat the player
 *  @param[in] leader who would lead
 *  @param[in] seed the random numbers
 *  @param[out] type the solo
 *  @return true when a solo is better
 */
bool bestSolo( const RulesT &rules, const std::vector<Card> &hand, int seat, int leader, std::uint64_t seed, GameTypeE &type );

} // namespace doko
