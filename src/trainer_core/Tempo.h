/** @file Tempo.h
 *  @brief „Tempo messen“ (docs/PLAN_1.4.md section 7, I10): how long this device takes for the expensive lesson
 *         makers and for a strong bot's move, what that means („flüssig“, „spürbar“, „langsam“), and how much less the
 *         lesson makers count on a slow device (the effort, a factor per device).
 *
 *  The measured items: the tasks of S1, S4, S5, S6, S7, B8, B9 and K9 (one task after the other, the rungs in turn,
 *  fixed seeds) and a move of the strong bots at the levels 2 to 4 (a bot game, every seat at that level, the
 *  samples capped by the time budget of the free game as at the table). Each item runs TempoItemSeconds, at least
 *  TempoMinRuns times; the whole run takes about half a minute.
 *
 *  The effort scales the samples and the searches of the expensive lesson makers (scaled()). It is 1 unless the
 *  slowest lesson's median task takes longer than EffortTargetMs; then it is the share that would bring it there,
 *  never below MinEffort. Every number has a floor of its own, so the truth of a task stays sound. On a fast device
 *  (and without a measurement) the effort is 1 and the tasks are exactly those of before.
 *
 *  No raylib; the run is a thread of its own, so the screen stays responsive.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Rules.h"

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace trainer
{

constexpr double BotBudgetMs      = 400.0;  ///< the time a strong bot's move may take on a device, in milliseconds
constexpr int    BotLeastSamples  = 6;      ///< the strong bot draws at least this many samples, however slow
constexpr double MinEffort        = 0.4;    ///< the lesson makers never count with less than this share (a start value)
constexpr double EffortTargetMs   = 1000.0; ///< the slowest lesson's median task should take at most this (start value)
constexpr double EffortStep       = 0.05;   ///< the effort is rounded down to steps of this
constexpr double TempoItemSeconds = 2.5;    ///< each item is measured this long (at least TempoMinRuns times)
constexpr int    TempoMinRuns     = 3;      ///< an item is measured at least this many times
constexpr int    TempoMaxRuns     = 400;    ///< and at most this many

/** Starting values of the verdicts, in milliseconds: a task (from „Weiter“ to the next task) and a bot's move. */
constexpr double TaskSmoothMs   = 400.0;  ///< a task's median up to this is „flüssig“
constexpr double TaskSmoothTop  = 1200.0; ///< if its slowest stays below this
constexpr double TaskNoticeMs   = 1500.0; ///< a task's median up to this is „spürbar“
constexpr double TaskNoticeTop  = 4000.0; ///< if its slowest stays below this; beyond: „langsam“
constexpr double MoveSmoothMs   = 250.0;  ///< a move's median up to this is „flüssig“ (the budget allows 400)
constexpr double MoveSmoothTop  = 600.0;  ///< if its slowest stays below this
constexpr double MoveNoticeMs   = 600.0;  ///< a move's median up to this is „spürbar“
constexpr double MoveNoticeTop  = 1500.0; ///< if its slowest stays below this; beyond: „langsam“

/** What an item measures. */
enum class TempoKindE
{
    TASK, ///< making a task of a lesson
    MOVE  ///< a strong bot's move at a level
};

/** How an item feels on this device. */
enum class VerdictE
{
    SMOOTH,     ///< „flüssig“
    NOTICEABLE, ///< „spürbar“
    SLOW        ///< „langsam“
};

/** One measured item. */
struct TempoItemT
{
    std::string m_id;                  ///< the lesson ("S1" …) or the level ("L2", "L3", "L4")
    TempoKindE  m_kind = TempoKindE::TASK; ///< a task or a move
    double      m_medianMs  = 0.0;     ///< the median time
    double      m_slowestMs = 0.0;     ///< the slowest time
    int         m_runs      = 0;       ///< tasks made or moves played
    int         m_samples   = 0;       ///< moves: the samples the time budget settled at (the level's own when not cut)
    int         m_own       = 0;       ///< moves: the level's own samples
};

/** The result of a measurement, kept in the progress. */
struct TempoT
{
    int                     m_day         = -1;  ///< the day it was measured (-1: never)
    double                  m_effort      = 1.0; ///< the effort of the lesson makers on this device (effortFor())
    double                  m_msPerSample = 0.0; ///< the strongest level's time per sample (seeds the bots' budget)
    std::vector<TempoItemT> m_items;             ///< the items
};

/** @brief The items of a measurement, in order: the lessons, then the levels.
 *  @return their ids ("S1" … "K9", "L2" … "L4")
 */
const std::vector<std::string> &tempoItems();

/** @brief The verdict on an item, by its median and its slowest time (the thresholds above).
 *  @param[in] item the item
 *  @return how it feels
 */
VerdictE verdict( const TempoItemT &item );

/** @brief The verdict on a whole measurement: the worst of its items.
 *  @param[in] tempo the measurement
 *  @return how the device feels (SMOOTH when nothing was measured)
 */
VerdictE overall( const TempoT &tempo );

/** @brief The effort of the lesson makers for the measured items: 1 when the slowest lesson's median task takes at
 *         most EffortTargetMs, else EffortTargetMs over it, rounded down to EffortStep, never below MinEffort.
 *         The moves do not count (the time budget looks after them).
 *  @param[in] items the measured items
 *  @return MinEffort to 1
 */
double effortFor( const std::vector<TempoItemT> &items );

/** @brief The median of some times.
 *  @param[in] times the times (any order)
 *  @return the middle one (the mean of the two middle ones), 0 for none
 */
double median( std::vector<double> times );

/** @brief The samples a strong bot draws under the time budget of a move (BotBudgetMs): the level's own, fewer when
 *         the device is too slow for them, never fewer than BotLeastSamples.
 *  @param[in] own the level's own samples (doko::levelSamples); 0 for a level without samples
 *  @param[in] msPerSample the time per sample measured so far on this device, 0 when not known yet
 *  @return the samples to draw; 0 for the level's own (nothing measured yet, or a level without samples)
 */
int budgetSamples( int own, double msPerSample );

/** @brief Sets the effort of the lesson makers on this device (from the stored measurement).
 *  @param[in] effort MinEffort to 1 (clamped)
 */
void setEffort( double effort );

/** @brief The effort of the lesson makers on this thread: the device's, or the one an EffortScope has set.
 *  @return MinEffort to 1
 */
double effort();

/** @brief A number of samples or searches of a lesson maker under the effort: unchanged at effort 1, else the share,
 *         but never below its floor.
 *  @param[in] full the number at full effort
 *  @param[in] least its floor (the number itself when it is smaller)
 *  @return the number to use
 */
int scaled( int full, int least );

/** Sets the effort of the current thread while it lives (the measurement runs at full effort). */
class EffortScope
{
public:
    /** @brief Sets the effort of this thread.
     *  @param[in] effort the effort while the scope lives
     */
    explicit EffortScope( double effort );

    /** @brief Gives the thread back the device's effort. */
    ~EffortScope();

    EffortScope( const EffortScope & )            = delete;
    EffortScope &operator=( const EffortScope & ) = delete;

private:
    double m_before; ///< the thread's setting before
};

/** A measurement running on a thread of its own: start(), then look at share() and items() each frame. */
class TempoRun
{
public:
    TempoRun() = default;

    /** @brief Stops a measurement still running and waits for its thread. */
    ~TempoRun();

    TempoRun( const TempoRun & )            = delete;
    TempoRun &operator=( const TempoRun & ) = delete;

    /** @brief Starts measuring (a measurement still running is stopped first).
     *  @param[in] rules the rules the tasks and games are made with (the player's)
     *  @param[in] seconds the time per item (TempoItemSeconds; the tests take less)
     *  @param[in] ids the items, empty for all of tempoItems()
     */
    void start( const doko::RulesT &rules, double seconds = TempoItemSeconds, std::vector<std::string> ids = {} );

    /** @brief Stops the measurement after the task or move it is at; nothing is kept. */
    void cancel();

    /** @brief Whether it is measuring now.
     *  @return true from start() until it is through or stopped
     */
    bool running() const { return m_running.load(); }

    /** @brief Whether it has measured every item.
     *  @return true then
     */
    bool finished() const { return m_finished.load(); }

    /** @brief How far it has come.
     *  @return 0 to 1
     */
    float share() const { return m_share.load(); }

    /** @brief The item it measures now.
     *  @return an index into ids()
     */
    int current() const { return m_current.load(); }

    /** @brief The items it measures.
     *  @return their ids
     */
    const std::vector<std::string> &ids() const { return m_ids; }

    /** @brief The items measured so far.
     *  @return them, in the order of ids()
     */
    std::vector<TempoItemT> items() const;

    /** @brief The result of a finished measurement.
     *  @param[in] day today's day number
     *  @return the items, the effort for them and the strongest level's time per sample
     */
    TempoT result( int day ) const;

private:
    /** @brief The measurement itself, on the thread.
     *  @param[in] rules the rules
     *  @param[in] seconds the time per item
     */
    void run( doko::RulesT rules, double seconds );

    std::thread              m_thread;            ///< the thread measuring
    std::vector<std::string> m_ids;               ///< the items
    std::atomic<bool>        m_cancel{ false };   ///< asked to stop
    std::atomic<bool>        m_running{ false };  ///< measuring now
    std::atomic<bool>        m_finished{ false }; ///< every item is measured
    std::atomic<float>       m_share{ 0.0f };     ///< how far it has come
    std::atomic<int>         m_current{ 0 };      ///< the item measured now
    mutable std::mutex       m_mutex;             ///< guards m_items and m_msPerSample
    std::vector<TempoItemT>  m_items;             ///< the items measured so far
    double                   m_msPerSample = 0.0; ///< the strongest level's time per sample
};

} // namespace trainer
