/** @file Mistakes.h
 *  @brief „Meine Fehler“: positions from the player's own counted free games in which the review found a clearly
 *         costly card. They are kept with the progress (the newest MistakesMax) and come back as tasks: the position
 *         is shown and the card asked for. Right is the best card or one nearly as good (SameValue). A position is
 *         done once it was answered right on two different days. Nothing is timed and nothing is taken away.
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Analysis.h"
#include "trainer_core/Task.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace trainer
{

/** One position kept for „Meine Fehler“. */
struct MistakeT
{
    int                      m_id = 0;        ///< its number, unique in the list (the task's key is "mine:" and it)
    std::string              m_round;         ///< the round with the finished game (doko::Round::save())
    int                      m_card = 0;      ///< the cards played in the game before the position (gameAt())
    std::string              m_played;        ///< the card the player played then (doko::code())
    std::vector<std::string> m_good;          ///< the best card and those nearly as good, the best first
    double                   m_loss = 0.0;    ///< what the card played cost on average, in game points
    std::string              m_why;           ///< the principle's text key ("tip.why.s1.smear"), empty when none
    int                      m_percent = 0;   ///< the principle's chance in percent (Fehl-Ass)
    int                      m_suit    = 0;   ///< the principle's suit, 0 to 3 (frei machen)
    int                      m_day     = 0;   ///< the day it was kept
    int                      m_right   = 0;   ///< the days it was answered right
    int                      m_rightDay = -1; ///< the last day it was answered right
    int                      m_askedDay = -1; ///< the last day it was asked
};

constexpr int    MistakesMax     = 30;   ///< at most this many positions are kept; older ones drop out
constexpr int    MistakesPerGame = 3;    ///< at most this many positions from one game (the most costly)
constexpr double MistakeLoss     = 0.25; ///< a card is clearly costly from this many game points on (a start value)
constexpr int    MistakeSolved   = 2;    ///< right on this many different days: the position is done
constexpr int    MistakeSession  = 5;    ///< at most this many positions in one session
constexpr int    MistakeChoices  = 4;    ///< at most this many cards to choose from

/** @brief Keeps the clearly costly cards of a reviewed game as positions: the most costly first, at most
 *         MistakesPerGame, none twice; past MistakesMax the oldest drop out.
 *  @param[in,out] list the positions kept
 *  @param[in] review the game's review (its costly cards were checked again with 300 deals)
 *  @param[in] round the round with the finished game, as doko::Round::save() writes it
 *  @param[in] today today's day number
 *  @return how many positions were added
 */
int storeMistakes( std::vector<MistakeT> &list, const GameReviewT &review, const std::string &round, int today );

/** @brief The positions to ask today: those not answered right today, the ones not asked for longest first.
 *  @param[in] list the positions kept
 *  @param[in] today today's day number
 *  @return their numbers (MistakeT::m_id), in the order to ask
 */
std::vector<int> dueMistakes( const std::vector<MistakeT> &list, int today );

/** @brief Notes the answer to a position. Right for the first time on a day counts; right on MistakeSolved days, the
 *         position is done and taken out. A wrong answer changes nothing but the day it was asked.
 *  @param[in,out] list the positions kept
 *  @param[in] id the position's number
 *  @param[in] correct the answer was right
 *  @param[in] today today's day number
 *  @return true when the position is done and was taken out
 */
bool mistakeAnswered( std::vector<MistakeT> &list, int id, bool correct, int today );

/** @brief The task of a position: the own hand, then the table as the player saw it (the parties as far as he could
 *         know them) with up to MistakeChoices cards to choose from, among them the good ones and the card played.
 *  @param[in] mistake the position
 *  @param[in] seed the other cards offered come from it
 *  @return the task (CARD_PLAY, lesson "mine", m_reviewKey "mine:" and the number), or nothing when the position
 *          cannot be read
 */
std::optional<TaskT> mistakeTask( const MistakeT &mistake, std::uint64_t seed );

/** @brief The tasks of a session: the first MistakeSession due positions. Positions that cannot be read are taken
 *         out of the list.
 *  @param[in,out] list the positions kept
 *  @param[in] today today's day number
 *  @param[in] seed the random numbers
 *  @return the tasks
 */
std::vector<TaskT> mistakeTasks( std::vector<MistakeT> &list, int today, std::uint64_t seed );

/** @brief The number of the position a task asks.
 *  @param[in] task a task of mistakeTask()
 *  @return the number, -1 for another task
 */
int mistakeId( const TaskT &task );

} // namespace trainer
