/** @file Tempo.cpp
 *  @brief „Tempo messen“: the measurement, the verdicts and the effort of the lesson makers on this device.
 *  @author DokoCount
 */
#include "trainer_core/Tempo.h"

#include "trainer_core/Generators.h"

#include "doko_core/Round.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace trainer
{

namespace
{

std::atomic<double>  g_effort{ 1.0 };    ///< the device's effort (setEffort())
thread_local double  g_threadEffort = 0.0; ///< the effort an EffortScope has set on this thread, 0 for none

using ClockT = std::chrono::steady_clock; ///< the clock of the measurement

/** @brief Milliseconds since a moment.
 *  @param[in] since the moment
 *  @return the time
 */
double msSince( ClockT::time_point since )
{
    return std::chrono::duration<double, std::milli>( ClockT::now() - since ).count();
}

/** @brief The verdict on a median and a slowest time.
 *  @param[in] median the median
 *  @param[in] slowest the slowest
 *  @param[in] smooth the median up to which it is smooth
 *  @param[in] smoothTop the slowest below which it may be smooth
 *  @param[in] notice the median up to which it is noticeable
 *  @param[in] noticeTop the slowest below which it may be noticeable
 *  @return the verdict
 */
VerdictE judge( double median, double slowest, double smooth, double smoothTop, double notice, double noticeTop )
{
    if ( median <= smooth && slowest < smoothTop )
        return VerdictE::SMOOTH;
    return median <= notice && slowest < noticeTop ? VerdictE::NOTICEABLE : VerdictE::SLOW;
}

} // namespace

const std::vector<std::string> &tempoItems()
{
    static const std::vector<std::string> items = { "S1", "S4", "S5", "S6", "S7", "B8", "B9", "K9", "L2", "L3", "L4" };
    return items;
}

VerdictE verdict( const TempoItemT &item )
{
    return item.m_kind == TempoKindE::TASK
               ? judge( item.m_medianMs, item.m_slowestMs, TaskSmoothMs, TaskSmoothTop, TaskNoticeMs, TaskNoticeTop )
               : judge( item.m_medianMs, item.m_slowestMs, MoveSmoothMs, MoveSmoothTop, MoveNoticeMs, MoveNoticeTop );
}

VerdictE overall( const TempoT &tempo )
{
    VerdictE worst = VerdictE::SMOOTH;
    for ( const TempoItemT &item : tempo.m_items )
        worst = std::max( worst, verdict( item ) );
    return worst;
}

double effortFor( const std::vector<TempoItemT> &items )
{
    double slowest = 0.0;
    for ( const TempoItemT &item : items )
        if ( item.m_kind == TempoKindE::TASK )
            slowest = std::max( slowest, item.m_medianMs );
    if ( slowest <= EffortTargetMs )
        return 1.0;
    const double steps = std::floor( EffortTargetMs / slowest / EffortStep + 1e-9 );
    return std::clamp( steps * EffortStep, MinEffort, 1.0 );
}

double median( std::vector<double> times )
{
    if ( times.empty() )
        return 0.0;
    std::sort( times.begin(), times.end() );
    const size_t n = times.size();
    return n % 2 == 1 ? times[ n / 2 ] : 0.5 * ( times[ n / 2 - 1 ] + times[ n / 2 ] );
}

int budgetSamples( int own, double msPerSample )
{
    if ( own <= 0 || msPerSample <= 0.0 )
        return 0;
    return std::clamp( static_cast<int>( BotBudgetMs / msPerSample ), BotLeastSamples, own );
}

void setEffort( double effort )
{
    g_effort.store( std::clamp( effort, MinEffort, 1.0 ) );
}

double effort()
{
    return g_threadEffort > 0.0 ? g_threadEffort : g_effort.load();
}

int scaled( int full, int least )
{
    const double e = effort();
    if ( e >= 1.0 )
        return full;
    return std::max( std::min( full, least ), static_cast<int>( std::lround( full * e ) ) );
}

EffortScope::EffortScope( double effort )
    : m_before( g_threadEffort )
{
    g_threadEffort = std::clamp( effort, MinEffort, 1.0 );
}

EffortScope::~EffortScope()
{
    g_threadEffort = m_before;
}

TempoRun::~TempoRun()
{
    cancel();
}

void TempoRun::start( const doko::RulesT &rules, double seconds, std::vector<std::string> ids )
{
    cancel();
    m_ids = ids.empty() ? tempoItems() : std::move( ids );
    {
        std::lock_guard<std::mutex> lock( m_mutex );
        m_items.clear();
        m_msPerSample = 0.0;
    }
    m_cancel   = false;
    m_finished = false;
    m_share    = 0.0f;
    m_current  = 0;
    m_running  = true;
    m_thread   = std::thread( &TempoRun::run, this, rules, seconds );
}

void TempoRun::cancel()
{
    m_cancel = true;
    if ( m_thread.joinable() )
        m_thread.join();
    m_running = false;
}

std::vector<TempoItemT> TempoRun::items() const
{
    std::lock_guard<std::mutex> lock( m_mutex );
    return m_items;
}

TempoT TempoRun::result( int day ) const
{
    std::lock_guard<std::mutex> lock( m_mutex );
    TempoT t;
    t.m_day         = day;
    t.m_items       = m_items;
    t.m_effort      = effortFor( m_items );
    t.m_msPerSample = m_msPerSample;
    return t;
}

void TempoRun::run( doko::RulesT rules, double seconds )
{
    // The measurement itself counts at full effort, so that the effort it leads to does not feed back on it.
    const EffortScope full( 1.0 );
    const int         count  = static_cast<int>( m_ids.size() );
    const double      itemMs = seconds * 1000.0;
    for ( int i = 0; i < count && !m_cancel; ++i )
    {
        m_current            = i;
        const std::string id = m_ids[ i ];
        TempoItemT        item;
        item.m_id = id;
        std::vector<double> times;
        const auto          begin = ClockT::now();
        auto                more  = [&]()
        {
            const double spent = msSince( begin );
            m_share = static_cast<float>( ( i + std::min( 1.0, spent / itemMs ) ) / count );
            const int runs = static_cast<int>( times.size() );
            return !m_cancel && runs < TempoMaxRuns && ( runs < TempoMinRuns || spent < itemMs );
        };
        if ( id.size() == 2 && id[ 0 ] == 'L' )
        {
            // A strong bot's move at a level: bot games with every seat at that level, the samples capped by the time
            // budget as at the table (FreePlay.cpp), the time per sample following the moves.
            item.m_kind        = TempoKindE::MOVE;
            const int    level = id[ 1 ] - '0';
            const int    own   = doko::levelSamples( level );
            double       perSample = 0.0;
            doko::Rng    rng( 0x7e3b0 + static_cast<std::uint64_t>( level ) );
            std::uint64_t moment = 1;
            item.m_own           = own;
            while ( more() )
            {
                doko::Rng  deal( detail::normalDeal( rules, rng ) );
                doko::Game game( rules, doko::dealHands( rules, deal ), rng.below( doko::PlayerCount ) );
                while ( !game.isOver() && more() )
                {
                    const int  samples = budgetSamples( own, perSample );
                    const auto t0      = ClockT::now();
                    const doko::Card card = doko::levelCard( game, level, moment++, samples );
                    const double     ms   = msSince( t0 );
                    game.play( card );
                    times.push_back( ms );
                    if ( own > 0 )
                    {
                        const double per = ms / ( samples > 0 ? samples : own );
                        perSample        = perSample > 0.0 ? 0.8 * perSample + 0.2 * per : per;
                    }
                }
            }
            const int cut  = budgetSamples( own, perSample );
            item.m_samples = cut > 0 ? cut : own;
            if ( own > 0 )
            {
                std::lock_guard<std::mutex> lock( m_mutex );
                m_msPerSample = perSample; // the levels come in rising order: the last is the strongest
            }
        }
        else if ( const LessonT *lesson = findLesson( id ) )
        {
            // A lesson's tasks one after the other, its rungs in turn, from fixed seeds (comparable between devices).
            item.m_kind     = TempoKindE::TASK;
            const int rungs = std::max( 1, static_cast<int>( lesson->m_rungs.size() ) );
            while ( more() )
            {
                const int  run = static_cast<int>( times.size() );
                const auto t0  = ClockT::now();
                makeTask( *lesson, run % rungs, false, rules, 0x5eed0 + static_cast<std::uint64_t>( run ) );
                times.push_back( msSince( t0 ) );
            }
        }
        if ( m_cancel )
            break;
        item.m_runs      = static_cast<int>( times.size() );
        item.m_medianMs  = median( times );
        item.m_slowestMs = times.empty() ? 0.0 : *std::max_element( times.begin(), times.end() );
        std::lock_guard<std::mutex> lock( m_mutex );
        m_items.push_back( item );
    }
    m_share    = m_cancel ? m_share.load() : 1.0f;
    m_finished = !m_cancel;
    m_running  = false;
}

} // namespace trainer
