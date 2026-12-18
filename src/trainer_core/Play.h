/** @file Play.h
 *  @brief Tasks the player plays himself (PLAN 4, stage 7; K8; P5; E5): the game is dealt from the task's seed, seat 0
 *         is the player, and each question's answer is read from the game when the question comes.
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Task.h"

#include "doko_core/Game.h"

namespace trainer
{

/** @brief The game of a play task, before the first card.
 *  @param[in] task the task
 *  @return the game; seat 0 is the player
 */
doko::Game startPlay( const TaskT &task );

/** @brief Reads a play question's answer from the game as it stands.
 *  @param[in] question the question (its m_compute says what)
 *  @param[in] game the game at the moment of the question
 *  @return the answer (a number, a choice index or a grid mask)
 */
int computeAnswer( const QuestionT &question, const doko::Game &game );

/** @brief Reads a play question's answer from the game and, where the answer can be explained in a sentence (who
 *         took a trick, who has won the guided game E5), the explanation too.
 *  @param[in,out] question the question; its m_answer, m_explain and m_explainArgs are set
 *  @param[in] game the game at the moment of the question
 */
void computeQuestion( QuestionT &question, const doko::Game &game );

/** @brief A figure's turn in a play task's game as the session plays it (Lesson.cpp): it says Re or Kontra first when
 *         its hand is strong (doko::botCalls(); not in the guided first game E5), then plays its card; the random
 *         numbers come from the deal and the place in the game, so a task plays the same every time.
 *  @param[in] task the task
 *  @param[in,out] game its game
 *  @pre a figure (seat 1 to 3) is to play
 */
void botTurn( const TaskT &task, doko::Game &game );

/** @brief Plays a play task's game with a bot in seat 0 and fills in all answers (tests, simulated learners,
 *         autoplay); the tricks become the task's steps.
 *  @param[in,out] task the task
 *  @return the finished game
 */
doko::Game playWithBot( TaskT &task );

/** @brief The tricks of a finished game as steps (for "Nachzählen" after a played game).
 *  @param[in,out] task the task; its steps are replaced
 *  @param[in] game the game
 */
void tricksAsSteps( TaskT &task, const doko::Game &game );

/** @brief Which cards of a grid question are in the other players' hands: for every choice (a card code) as
 *         many set bits as copies of that card are out, the first copies first.
 *  @param[in] choices the card codes of the grid, copies listed twice
 *  @param[in] game the game as it stands
 *  @param[in] seat the player who looks
 *  @return the bit mask
 */
int cardsOutMask( const std::vector<std::string> &choices, const doko::Game &game, int seat );

} // namespace trainer
