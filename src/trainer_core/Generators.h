/** @file Generators.h
 *  @brief The pieces the lessons' task makers share, and the makers of each course (inside trainer_core only).
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Lessons.h"

#include "doko_core/Bot.h"

namespace trainer::detail
{

constexpr int TempoMs[ 4 ] = { 0, 1600, 1000, 600 }; ///< milliseconds per trick: by tap, slow, medium, fast

/** @brief A random card of the deck in use.
 *  @param[in] rules the deck
 *  @param[in,out] rng random numbers
 *  @return the card
 */
doko::Card randomCard( const doko::RulesT &rules, doko::Rng &rng );

/** @brief The questions of a sequence of tricks: after every queryEvery steps and after the last, for the
 *         counted steps from the first step on.
 *  @param[in,out] task the task; its steps are made
 *  @param[in] queryEvery ask after every so many tricks; 0: only at the end
 *  @param[in] prompt the text key
 *  @param[in] param the value for the text
 *  @param[in] first the first step that counts (steps before it are not tricks)
 */
void askRunning( TaskT &task, int queryEvery, const char *prompt, int param, int first = 0 );

/** @brief A step showing a trick of a game.
 *  @param[in] trick the trick
 *  @return the step
 */
StepT trickStep( const doko::TrickT &trick );

/** @brief A step showing the own hand.
 *  @param[in] cards the cards
 *  @return the step
 */
StepT handStep( const std::vector<doko::Card> &cards );

/** @brief A step showing a situation in words.
 *  @param[in] text the text key
 *  @param[in] args the values for the text
 *  @param[in] cards cards shown with it
 *  @return the step
 */
StepT situationStep( const std::string &text, const std::vector<std::string> &args,
                     const std::vector<doko::Card> &cards = {} );

/** @brief A question asking for a number.
 *  @param[in] after the step it follows
 *  @param[in] answer the right number
 *  @param[in] prompt the text key
 *  @param[in] param the value for the text
 *  @return the question
 */
QuestionT numberQuestion( int after, int answer, const char *prompt, int param = 0 );

/** @brief A question with choices.
 *  @param[in] after the step it follows
 *  @param[in] choices the choices
 *  @param[in] answer the index of the right one
 *  @param[in] prompt the text key
 *  @param[in] param the value for the text
 *  @return the question
 */
QuestionT choiceQuestion( int after, std::vector<std::string> choices, int answer, const char *prompt, int param = 0 );

/** @brief A yes-or-no question.
 *  @param[in] after the step it follows
 *  @param[in] yes the right answer
 *  @param[in] prompt the text key
 *  @param[in] param the value for the text
 *  @return the question (choice 0 no, 1 yes)
 */
QuestionT yesNo( int after, bool yes, const char *prompt, int param = 0 );

/** @brief A bot game, by default a normal one (no wedding), so that the parties are those of the Kreuz-Damen.
 *  @param[in] rules the deck
 *  @param[in,out] rng random numbers; the seed is taken from it
 *  @param[in] normal true: draw again until the game is no wedding
 *  @param[in] soloChance the chance of a solo by a random player (watch tasks with solos)
 *  @return the finished game
 */
doko::Game botGame( const doko::RulesT &rules, doko::Rng &rng, bool normal = true, double soloChance = 0.0 );

/** @brief The same game replayed up to a number of tricks (with the announcements made by then).
 *  @param[in] game the finished game
 *  @param[in] tricks how many tricks to replay
 *  @return the game at that point
 */
doko::Game replayPrefix( const doko::Game &game, int tricks );

/** @brief Fills the parties of a task from a game.
 *  @param[in,out] task the task
 *  @param[in] game the game
 */
void setParties( TaskT &task, const doko::Game &game );

/** @brief A deal seed whose game is a normal game (no wedding) for seat 0 to play.
 *  @param[in] rules the deck
 *  @param[in,out] rng random numbers
 *  @return the seed for doko::playBotGame / startPlay
 */
std::uint64_t normalDeal( const doko::RulesT &rules, doko::Rng &rng );

/** @brief Stages 6 to 10 of the Augen course (decisions, playing, hidden parties, both sides, the long evening).
 *  @param[in,out] task the task, type and rules set
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeCountTask( TaskT &task, const RungT &rung, doko::Rng &rng );

/** @brief A11, „Am lauten Tisch“: gives three characters at the table something to say while the tricks run.
 *  @param[in,out] task the task with its steps; m_talk is filled, at most one line a step, none twice
 *  @param[in] level 1 harmless talk, 2 with numbers, 3 with questions that want a reply too
 *  @param[in,out] rng random numbers
 */
void addTalk( TaskT &task, int level, doko::Rng &rng );

/** @brief K2 to K8: keeping track of cards.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeCardTrackTask( TaskT &task, const RungT &rung, doko::Rng &rng );

/** @brief P1 to P5: finding the partner.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makePartyTask( TaskT &task, const RungT &rung, doko::Rng &rng );

/** @brief K9: how likely a plain-suit card goes through.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeSuitRunTask( TaskT &task, const RungT &rung, doko::Rng &rng );

/** @brief S1 to S3, Spielführung: which card to add, the endgame, solo or not.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makePlayTask( TaskT &task, const RungT &rung, doko::Rng &rng );

/** @brief B1 to B8: judging a hand.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeHandTask( TaskT &task, const RungT &rung, doko::Rng &rng );

/** @brief E1 to E4, Doppelkopf von null: the cards, trump and plain, following suit, who takes a trick, the parties.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty (m_variant says which kind of question)
 *  @param[in,out] rng random numbers
 */
void makeBasicsTask( TaskT &task, const RungT &rung, doko::Rng &rng );

/** @brief E5, a first game with open cards: the player plays seat 0, the others' hands lie open, no announcements;
 *         now and then who takes the trick, at the end who has won.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty (m_aids 1: which cards may be played is said at every turn)
 *  @param[in,out] rng random numbers
 */
void makeOpenGame( TaskT &task, const RungT &rung, doko::Rng &rng );

/** @brief Sorts cards as the hand is sorted on the screen: trumps first, the highest first, then the plain suits.
 *  @param[in,out] cards the cards
 *  @param[in] game the game (its trumps)
 */
void sortForShow( std::vector<doko::Card> &cards, const doko::Game &game );

/** @brief The table as the player sees it: the running trick, the Augen and the announcements, the voids shown.
 *  @param[in] game the game at the moment
 *  @return the view, the hands hidden
 */
TableViewT tableView( const doko::Game &game );

} // namespace trainer::detail
