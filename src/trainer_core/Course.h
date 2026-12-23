/** @file Course.h
 *  @brief The player's progress and the rules that steer it: difficulty, stage tests, repetition (PLAN 4).
 *
 *  - The difficulty of a lesson aims at 80 to 90 % right: nine of the last ten right make it harder, fewer than
 *    seven of ten easier, two mistakes in a row step back at once (the last aid comes back).
 *  - At the test rung with nine of ten right the stage test starts; passed, the lesson is mastered.
 *  - Cards, trick patterns and lessons go into a box system (five boxes, 1, 2, 4, 8, 16 days).
 *
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Analysis.h"
#include "trainer_core/Errors.h"
#include "trainer_core/Lessons.h"
#include "trainer_core/Mistakes.h"
#include "trainer_core/Tempo.h"

#include "doko_core/Game.h"
#include "doko_core/Round.h"

#include <array>
#include <map>
#include <string>
#include <vector>

namespace trainer
{

constexpr int    WindowSize = 10;   ///< the results the difficulty looks at
constexpr double StepUp     = 0.9;  ///< this share right makes it harder
constexpr double StepDown   = 0.7;  ///< below this share it gets easier
constexpr int    BoxCount   = 5;    ///< the boxes of the repetition

/** Where a player stands in one lesson. */
struct LessonStateT
{
    int               m_rung        = 0;     ///< the current difficulty
    std::vector<bool> m_window;              ///< the last results at this rung, newest last
    int               m_wrongStreak = 0;     ///< mistakes in a row
    bool              m_testing     = false; ///< the stage test is running
    int               m_testDone    = 0;     ///< tasks of the test done
    int               m_testRight   = 0;     ///< tasks of the test right
    double            m_testSeconds = 0.0;   ///< time spent in the test
    bool              m_mastered    = false; ///< the stage test has been passed
    int               m_tasks       = 0;     ///< tasks done in this lesson
    int               m_right       = 0;     ///< of them right
};

/** One item of the repetition. */
struct ReviewItemT
{
    int m_box = 0; ///< 0 (every day) to 4 (every 16 days)
    int m_due = 0; ///< the day it is due
};

/** One result of the probe (PLAN 6, Zählprobe). */
struct ProbeT
{
    int m_day   = 0; ///< the day
    int m_right = 0; ///< games counted exactly
    int m_total = 0; ///< games in the probe
};

/** One game of a real evening (PLAN 6, Abendprotokoll). */
struct LogEntryT
{
    int m_day    = 0; ///< the day
    int m_own    = 0; ///< what the player counted
    int m_actual = 0; ///< what the tricks held
};

/** The games played under one setting of the rules (free games and the lessons' own games). */
struct GameStatsT
{
    int m_games  = 0; ///< games played
    int m_won    = 0; ///< games the player's party won
    int m_score  = 0; ///< the player's game points, summed
    int m_augen  = 0; ///< the Augen of the player's party, summed
    int m_re     = 0; ///< games the player was Re
    int m_solos  = 0; ///< solos the player played
    int m_soloWon = 0; ///< of them won
    int m_calls  = 0; ///< games the player announced in
    int m_undos  = 0; ///< cards taken back
    int m_tips   = 0; ///< tips asked for
    int m_asked  = 0; ///< counting questions asked during the games
    int m_askedRight = 0; ///< of them answered exactly
    int m_crib   = 0; ///< games played with the Spickzettel open
};

/** The counted free games with one character at the table (the Bilanz gegen die Figuren). */
struct CharacterStatsT
{
    int m_games       = 0; ///< games with the character at the table
    int m_together    = 0; ///< of them in the same party as the player
    int m_wonTogether = 0; ///< of them won together
    int m_against     = 0; ///< games in the other party
    int m_wonAgainst  = 0; ///< of them won by the player
    int m_lostAgainst = 0; ///< of them lost by the player (the rest: nobody won)
    int m_score       = 0; ///< the player's game points in these games, summed
};

/** One finished tournament round of 24 games. */
struct TournamentT
{
    int m_day   = 0; ///< the day it ended
    int m_level = 0; ///< the opponents' level
    int m_total = 0; ///< the player's sum on the list
    int m_place = 0; ///< the player's place at the table, 1 to 4
};

/** The costly cards of the reviewed games for one reason (the error profile, "Fehlerbild"). */
struct ProfileEntryT
{
    int    m_count = 0;   ///< how many cards
    double m_loss  = 0.0; ///< what they cost together, in game points
};

/** What was done on one day towards the day's goal (trainer::dayGoal, Goal.h); counted from 0 on each new day. */
struct TodayT
{
    int m_day      = -1; ///< the day the counts are for
    int m_repeats  = 0;  ///< repetition tasks done
    int m_steps    = 0;  ///< stages reached in lessons (trainer::stageReached)
    int m_mistakes = 0;  ///< positions of „Meine Fehler“ asked
    int m_placed   = 0;  ///< placements taken
};

/** At most this many free games wait for their review for the error profile; older ones are dropped. */
constexpr int ProfilePendingMax = 12;

/** Everything that is saved. */
struct ProgressT
{
    doko::RulesT                        m_rules;      ///< the deck and the house rules
    std::map<std::string, LessonStateT> m_lessons;    ///< by lesson id
    std::map<std::string, ReviewItemT>  m_review;     ///< by item key ("card:HA", "pattern:ATK9", "lesson:A3")
    std::map<std::string, int>          m_errors;     ///< how often each kind of mistake happened
    std::map<std::string, std::string>  m_choices;    ///< chosen memory techniques and other choices
    std::vector<int>                    m_days;       ///< the days on which the player practised
    std::vector<ProbeT>                 m_probes;     ///< the probes taken
    std::vector<LogEntryT>              m_log;        ///< the games of real evenings
    std::vector<std::string>            m_badges;     ///< the badges earned, in order
    std::vector<std::array<int, 2>>     m_calibration; ///< B3: the chance chosen (0 to 4) and the rollout's win %
    int                                 m_dailyDone   = -1; ///< the last day the game of the day was played
    int                                 m_puzzleDone  = -1; ///< the last day the puzzle of the day was solved
    std::vector<std::array<int, 3>>     m_puzzleLog;   ///< the puzzles solved: day, wrong cards tried, seconds
    std::vector<std::array<int, 3>>     m_dailyLog;    ///< the games of the day: day, counts right (0 to 2), seconds
    std::map<std::string, GameStatsT>   m_gameStats;   ///< the games played, by rulesKey()
    double                              m_rating = 1000.0; ///< the player's rating in the free games (doko::updateRating)
    std::map<int, std::array<int, 4>>   m_countDays;   ///< by day: counting answers in lessons and right, in games and right
    std::map<int, std::array<int, 2>>   m_dayState;    ///< by day, as it stood at its end: the rating, lessons mastered
    std::vector<TournamentT>            m_tournaments; ///< the finished tournament rounds
    std::map<std::string, ProfileEntryT> m_profile;    ///< the error profile, by reason key ("review.fox", "other")
    int                                 m_profileGames = 0; ///< the games reviewed for it
    std::vector<std::string>            m_profilePending; ///< counted free games not yet reviewed (doko::Round::save())
    std::map<std::string, CharacterStatsT> m_characters; ///< the counted free games by character id ("greta")
    std::vector<MistakeT>               m_mistakes;    ///< „Meine Fehler“: the positions kept from reviewed games
    TodayT                              m_today;       ///< what was done today towards the day's goal
    TempoT                              m_tempo;       ///< „Tempo messen“ on this device (kept on an import)
};

/** One stretch of the look back. */
struct StretchT
{
    int m_asked      = 0;  ///< counting answers in the lessons
    int m_right      = 0;  ///< of them right
    int m_gameAsked  = 0;  ///< counting questions during free games
    int m_gameRight  = 0;  ///< of them right
    int m_days       = 0;  ///< days with practice
    int m_rating     = -1; ///< the rating at its end, -1 when not known
    int m_mastered   = -1; ///< the lessons mastered at its end, -1 when not known
};

constexpr int StretchDays = 14; ///< the length of a stretch of the look back
constexpr int StretchBack = 28; ///< how many days earlier the first one ends

/** The look back („Rückblick“): two weeks four weeks ago beside the last two weeks. */
struct LookBackT
{
    StretchT m_then; ///< the two weeks that ended StretchBack days ago
    StretchT m_now;  ///< the last two weeks, today included
};

/** @brief Compares the last two weeks with the two weeks four weeks earlier.
 *  @param[in] progress the progress
 *  @param[in] today the day number
 *  @return both stretches
 */
LookBackT lookBack( const ProgressT &progress, int today );

/** @brief Notes how the day stands (rating and lessons mastered), for a later look back.
 *  @param[in,out] progress the progress
 *  @param[in] today the day number
 */
void noteDay( ProgressT &progress, int today );

/** @brief The key under which games with these rules are counted: the rules that change the game and the
 *         opponents' level.
 *  @param[in] rules the rules
 *  @param[in] level the opponents' level, 0 to doko::LevelCount - 1
 *  @return e.g. "n0 d1 s2 p1 L3"
 */
std::string rulesKey( const doko::RulesT &rules, int level );

/** @brief Reads a key made by rulesKey().
 *  @param[in] key the key
 *  @param[out] rules the settings
 *  @param[out] level the opponents' level
 *  @return false when it is none
 */
bool readRulesKey( const std::string &key, doko::RulesT &rules, int &level );

/** @brief The settings for lessons, exercises and puzzles: the house rules added in 1.5 (Karlchen fangen,
 *         Hyperschweine, Pflichtsoli, Armut) count in the free game only.
 *  @param[in] rules the player's settings
 *  @return the settings without them
 */
doko::RulesT lessonRules( doko::RulesT rules );

/** @brief Counts a finished game for the player in seat 0 and updates the rating.
 *  @param[in,out] progress the progress
 *  @param[in] game the finished game
 *  @param[in] level the opponents' level
 *  @param[in] undos cards taken back in it
 *  @param[in] tips tips asked for in it
 */
void countGame( ProgressT &progress, const doko::Game &game, int level, int undos = 0, int tips = 0 );

/** @brief Counts a finished free game for the characters at the table: with them, together, against them.
 *  @param[in,out] progress the progress
 *  @param[in] game the finished game; the player is seat 0
 *  @param[in] cast per seat the index into doko::character(), -1 for none (seat 0, the player)
 */
void countCharacters( ProgressT &progress, const doko::Game &game, const std::array<int, doko::PlayerCount> &cast );

/** @brief Adds a game's review to the error profile: each costly card under its reason ("other" without one).
 *  @param[in,out] progress the progress
 *  @param[in] review the review of one game
 */
void addReview( ProgressT &progress, const GameReviewT &review );

/** @brief Puts a counted free game into the queue for the error profile (the oldest drop out past
 *         ProfilePendingMax).
 *  @param[in,out] progress the progress
 *  @param[in] round the round with the finished game, as doko::Round::save() writes it
 */
void queueReview( ProgressT &progress, const std::string &round );

/** @brief The reasons of the error profile, the most costly first.
 *  @param[in] progress the progress
 *  @return the reason keys with their entries
 */
std::vector<std::pair<std::string, ProfileEntryT>> profileRanking( const ProgressT &progress );

/** @brief The days in a row the player has practised, with up to two free days in each week (PLAN 5, Serie).
 *  @param[in] days the days practised, ascending
 *  @param[in] today today's day number
 *  @return the length of the series in practice days (0 when it is broken)
 */
int streak( const std::vector<int> &days, int today );

/** What a submitted task did. */
struct FeedbackT
{
    bool                m_correct     = false; ///< every question right
    std::vector<bool>   m_right;               ///< per question
    std::vector<ErrorE> m_errors;              ///< per question (NONE when right)
    bool                m_harder      = false; ///< the difficulty went up
    bool                m_easier      = false; ///< the difficulty went down
    bool                m_testStarted = false; ///< the stage test begins with the next task
    bool                m_passed      = false; ///< the stage test was passed with this task
    bool                m_failed      = false; ///< the stage test was failed with this task
};

/** The course: lessons, their states and the repetition. */
class Course
{
public:
    /** @brief Works on a player's progress.
     *  @param[in,out] progress the progress; the course changes it
     */
    explicit Course( ProgressT &progress )
        : m_progress( progress )
    {
    }

    /** @brief Whether a lesson is on the course map: some are shown only when switched on (LessonT::m_switch).
     *  @param[in] lesson the lesson
     *  @return true when shown
     */
    bool shown( const LessonT &lesson ) const;

    /** @brief Whether a lesson may be played: it is shown, and the lessons it needs are mastered.
     *  @param[in] id the lesson
     *  @return true when open
     */
    bool unlocked( const std::string &id ) const;

    /** @brief Whether a lesson's test has been passed.
     *  @param[in] id the lesson
     *  @return true when mastered
     */
    bool mastered( const std::string &id ) const;

    /** @brief The state of a lesson.
     *  @param[in] id the lesson
     *  @return it (a fresh one if the lesson was never played)
     */
    LessonStateT state( const std::string &id ) const;

    /** @brief The next task of a lesson, at its current difficulty or as part of its test.
     *  @param[in] id the lesson
     *  @param[in] seed the task's seed
     *  @return the task
     */
    TaskT next( const std::string &id, std::uint64_t seed ) const;

    /** @brief Records the answers to a task and steers the difficulty.
     *  @param[in] task the task as shown
     *  @param[in] answers one per question
     *  @param[in] seconds the time the whole task took
     *  @param[in] day the day number (days since some fixed day)
     *  @return what happened
     */
    FeedbackT submit( const TaskT &task, const std::vector<int> &answers, double seconds, int day );

    /** @brief Records the placement test: the lessons it lets the player skip count as mastered; the player leaves
     *         the beginner's path (the choice "beginner", Recommend.h).
     *  @param[in] task the placement task
     *  @param[in] answers its answers
     *  @param[in] seconds the time per question
     *  @return how many lessons were skipped
     */
    int place( const TaskT &task, const std::vector<int> &answers, const std::vector<double> &seconds );

    /** @brief The repetition items due on a day.
     *  @param[in] day the day number
     *  @return their keys
     */
    std::vector<std::string> due( int day ) const;

    /** @brief Records a repetition item as right or wrong.
     *  @param[in] key the item
     *  @param[in] right whether it was right
     *  @param[in] day the day number
     */
    void review( const std::string &key, bool right, int day );

private:
    ProgressT &m_progress; ///< the player's progress
};

/** @brief The points a session earns: the share right of 240 (PLAN 5).
 *  @param[in] right tasks right
 *  @param[in] total tasks
 *  @return 0 to 240
 */
int sessionPoints( int right, int total );

/** @brief The level a session's points reach: 0 lost, 1 won (121), 2 keine 90 (151), 3 keine 60 (181),
 *         4 keine 30 (211), 5 schwarz (240).
 *  @param[in] points 0 to 240
 *  @return 0 to 5
 */
int winLevel( int points );

/** @brief The repetition key of a trick pattern: its ranks, highest first ("ATK9" ...).
 *  @param[in] cards the cards
 *  @return the key
 */
std::string patternKey( const std::vector<doko::Card> &cards );

/** @brief Writes the progress as JSON.
 *  @param[in] progress the progress
 *  @return the text
 */
std::string saveProgress( const ProgressT &progress );

/** @brief Reads the progress from JSON; a broken text gives a fresh progress.
 *  @param[in] text the text
 *  @param[out] progress the progress read
 *  @return false when the text could not be read
 */
bool loadProgress( const std::string &text, ProgressT &progress );

} // namespace trainer
