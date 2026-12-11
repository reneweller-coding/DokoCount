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

#include "doko_core/Bot.h"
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

constexpr int EndgameScoreUnit = 1000; ///< solveEndgameScore(): one game point, worth more than all Augen together

/** @brief Like solveEndgame(), but what counts first is the game's result in game points (TSR 7.2, with the
 *         announcements and the special points of 7.2.3: Doppelkopf, Fuchs, Karlchen), and only then the Augen.
 *  @param[in] game the game; at most three tricks may be left, or it takes long
 *  @param[in] party the party whose result counts
 *  @return the party's game points times EndgameScoreUnit plus its Augen, with best play by both sides
 */
int solveEndgameScore( const Game &game, PartyE party );

/** Reading the play for the bots at the table and the tip: measured in the arena (1000 deals among simple bots,
 *  11.12.2026) +0.13 game points per game against not reading (95 %: 0.06). */
constexpr double ReadMiss = 0.5;

/** How the strong bot thinks (tools/arena compares settings); the levels add ReadMiss, the lessons' truth uses the
 *  defaults. */
struct StrongOptionsT
{
    double m_miss        = 1.0;  ///< reading the play: weight of a world per card the model would not play (1: off)
    bool   m_softRules   = true; ///< the older fixed conclusions from the play (aces led or not)
    int    m_exactTricks = 3;    ///< the last tricks of each sampled world are solved exactly
    int    m_threads     = 0;    ///< threads for the worlds, 0: as many as the device has (at most 8)
    BotStyleT m_model;           ///< the simple bot that plays the worlds out and stands for the others when reading
    double m_trumpLead   = 0.0;  ///< a bonus in utility for leading a trump (a character who likes to draw trumps)
    double m_callMiss    = 1.0;  ///< reading the announcements: weight of a world where a caller's hand is weak
};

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
 *  @param[in] seed the random numbers; the same seed gives the same values, whatever the threads
 *  @param[in] options how to think
 *  @return one entry per different allowed card, best first
 */
std::vector<CardValueT> evaluateCards( const Game &game, int samples, std::uint64_t seed,
                                       const StrongOptionsT &options = StrongOptionsT() );

/** @brief The card the strong bot plays.
 *  @param[in] game the game; the bot is toPlay()
 *  @param[in] samples the worlds sampled per decision (about 30 is quick and strong)
 *  @param[in] seed the random numbers
 *  @param[in] options how to think
 *  @return the card
 */
Card strongCard( const Game &game, int samples, std::uint64_t seed, const StrongOptionsT &options = StrongOptionsT() );

/** @brief Lets the strong bot to play announce Re/Kontra or keine 90 when a rollout says it pays.
 *  @param[in,out] game the game
 *  @param[in] seed the random numbers
 *  @param[in] bias added to the margin an announcement must bring (game points): above 0 careful, below 0 bold
 */
void strongCalls( Game &game, std::uint64_t seed, double bias = 0.0 );

/** @brief The best solo for a hand, if a solo pays more than the normal game (rollouts against the simple bots).
 *  @param[in] rules the settings
 *  @param[in] hand the hand
 *  @param[in] seat the player
 *  @param[in] leader who would lead
 *  @param[in] seed the random numbers
 *  @param[out] type the solo
 *  @param[in] margin what a solo must bring on average (game points; 0.5: about a normal game won)
 *  @return true when a solo is better
 */
bool bestSolo( const RulesT &rules, const std::vector<Card> &hand, int seat, int leader, std::uint64_t seed, GameTypeE &type,
               double margin = 0.5 );

} // namespace doko
