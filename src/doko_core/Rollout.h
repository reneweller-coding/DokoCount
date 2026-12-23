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

#include "doko_core/Bot.h"
#include "doko_core/Game.h"

#include <optional>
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
 *  @param[in] state the game so far (a normal game or an Armut: no wedding, no solo)
 *  @param[in] seat the player whose view counts, 0 to 3
 *  @param[in] games how many deals
 *  @param[in] seed the random numbers; the same seed gives the same result
 *  @return the outcomes
 */
RolloutT rollout( const Game &state, int seat, int games, std::uint64_t seed );

/** @brief Like rollout(), for any announcement levels: each deal is played out once per level, the player making
 *         that announcement now (NONE: nothing), the bots' choices the same in every branch.
 *  @param[in] state the game so far (a normal game)
 *  @param[in] seat the player
 *  @param[in] levels the levels to try; each must be allowed now (Game::mayCall) or NONE
 *  @param[in] games how many deals
 *  @param[in] seed the random numbers; the same seed gives the same result
 *  @return per level the player's average score, in the order of levels
 */
std::vector<double> rolloutCalls( const Game &state, int seat, const std::vector<CallE> &levels, int games,
                                  std::uint64_t seed );

/** @brief One possible world for a player: the cards he cannot see dealt at random (fitting the shown voids), and
 *         everything that has happened replayed on it.
 *  @param[in] state the game so far
 *  @param[in] seat the player whose view counts
 *  @param[in,out] rng random numbers
 *  @return the game in that world at the same moment, or nothing when no fitting deal was found
 */
std::optional<Game> sampleWorld( const Game &state, int seat, Rng &rng );

/** @brief Like sampleWorld(), and how well the world explains what the others did (reading the play).
 *
 *  Each card another player has played is compared with the card the simple bot would have played in his place
 *  in this world; a card it would not have played multiplies the weight by miss. So worlds in which the others'
 *  play makes sense count more: who did not smear on his partner's trick probably has no full card, who led
 *  trumps probably has many. The simple bot stands for "a sensible player" here.
 *  @param[in] state the game so far
 *  @param[in] seat the player whose view counts
 *  @param[in,out] rng random numbers
 *  @param[out] weight the world's weight, 1 when everything fits the model
 *  @param[in] miss the factor for a card the model would not have played (1: no reading)
 *  @param[in] softRules also apply the older fixed conclusions (aces not led, aces not played in the first run)
 *  @param[in] model the simple bot that stands for a sensible player
 *  @param[in] callMiss the factor for an announcement before the first card from a hand that is not strong in
 *             this world (1: announcements are not read)
 *  @return the game in that world at the same moment, or nothing when no fitting deal was found
 */
std::optional<Game> sampleWorld( const Game &state, int seat, Rng &rng, double &weight, double miss, bool softRules,
                                 const BotStyleT &model = BotStyleT(), double callMiss = 1.0 );

/** @brief What a solo would bring: the other hands dealt at random many times, the solo played by bots.
 *  @param[in] rules the settings
 *  @param[in] hand the soloist's hand
 *  @param[in] seat the soloist
 *  @param[in] leader who leads to the first trick
 *  @param[in] type the kind of solo
 *  @param[in] games how many deals
 *  @param[in] seed the random numbers
 *  @return m_win the soloist's share of won games, m_evPass his average score (three times the game value),
 *          m_tricks his tricks
 */
RolloutT rolloutSolo( const RulesT &rules, const std::vector<Card> &hand, int seat, int leader, GameTypeE type, int games,
                      std::uint64_t seed );

/** @brief What taking the trumps of an Armut would bring: the other hands dealt at random many times so that the poor
 *         player holds as many trumps as he said, the cards exchanged as a bot would, the game played by bots.
 *  @param[in] rules the settings
 *  @param[in] hand the hand of the one who thinks about it
 *  @param[in] taker his seat
 *  @param[in] poor the seat of the Armut
 *  @param[in] given how many trumps are handed over
 *  @param[in] leader who leads to the first trick
 *  @param[in] games how many deals
 *  @param[in] seed the random numbers
 *  @return his average score
 */
double rolloutPoverty( const RulesT &rules, const std::vector<Card> &hand, int taker, int poor, int given, int leader,
                       int games, std::uint64_t seed );

} // namespace doko
