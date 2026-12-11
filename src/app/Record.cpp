/** @file Record.cpp
 *  @brief Recording a video (see Record.h).
 *  @author DokoCount
 */
#include "app/Record.h"

#include "raylib.h"
#include "rlgl.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

namespace app
{

namespace
{

constexpr size_t QueueMax = 24; ///< frames waiting at most (a 1080p frame is 8 MB)

} // namespace

Recorder::~Recorder()
{
    finish();
}

bool Recorder::start( const OptionsT &options )
{
    if ( options.m_record.empty() )
        return false;
    std::error_code error;
    std::filesystem::create_directories( options.m_record, error );
    if ( error )
        return false;
    // The app moves into its assets folder soon: the folder is kept as a full path.
    m_dir   = std::filesystem::absolute( options.m_record ).generic_string();
    m_limit = std::max( 1, options.m_seconds * std::max( 1, options.m_fps ) );
    // The audio's decisions and the effects go to stderr; a recording keeps them next to the frames.
    std::freopen( ( m_dir + "/events.log" ).c_str(), "w", stderr );
    std::fprintf( stderr, "record: fps %d size %dx%d\n", options.m_fps, options.m_width, options.m_height );
    std::fflush( stderr );
    const unsigned workers = std::clamp( std::thread::hardware_concurrency() / 2, 2u, 6u );
    for ( unsigned i = 0; i < workers; ++i )
        m_threads.emplace_back( &Recorder::work, this );
    m_active = true;
    return true;
}

int Recorder::capture( double now )
{
    if ( !m_active )
        return m_frames;
    if ( m_frames == 0 )
    {
        // The events of the log before this time belong to frames that were not kept.
        std::fprintf( stderr, "record: start %.3f\n", now );
        std::fflush( stderr );
    }
    rlDrawRenderBatchActive(); // what was drawn must be in the frame before it is read
    const int w = GetRenderWidth();
    const int h = GetRenderHeight();
    JobT      job;
    char      name[ 32 ];
    std::snprintf( name, sizeof( name ), "/frame_%06d.png", m_frames + 1 );
    job.m_path   = m_dir + name;
    job.m_pixels = static_cast<unsigned char *>( rlReadScreenPixels( w, h ) );
    job.m_width  = w;
    job.m_height = h;
    {
        std::unique_lock<std::mutex> lock( m_lock );
        m_room.wait( lock, [this] { return m_queue.size() < QueueMax; } );
        m_queue.push_back( std::move( job ) );
    }
    m_more.notify_one();
    return ++m_frames;
}

void Recorder::work()
{
    for ( ;; )
    {
        JobT job;
        {
            std::unique_lock<std::mutex> lock( m_lock );
            m_more.wait( lock, [this] { return m_closing || !m_queue.empty(); } );
            if ( m_queue.empty() )
                return;
            job = std::move( m_queue.front() );
            m_queue.pop_front();
        }
        m_room.notify_one();
        Image image = { job.m_pixels, job.m_width, job.m_height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
        ExportImage( image, job.m_path.c_str() );
        UnloadImage( image );
    }
}

void Recorder::finish()
{
    if ( !m_active )
        return;
    {
        std::lock_guard<std::mutex> lock( m_lock );
        m_closing = true;
    }
    m_more.notify_all();
    for ( std::thread &t : m_threads )
        t.join();
    m_threads.clear();
    m_active = false;
    std::fprintf( stderr, "record: frames %d\n", m_frames );
    std::fflush( stderr );
}

void App::recordNote()
{
    // The log gets a line when the run reaches a place worth a chapter mark in the finished video.
    static bool result = false, review = false;
    const bool  nowResult = m_screen == ScreenE::FREE && m_free.m_step == 2;
    const bool  nowReview = m_screen == ScreenE::REVIEW;
    if ( ( nowResult && !result ) || ( nowReview && !review ) )
    {
        std::fprintf( stderr, "record: mark %s %.3f\n", nowResult && !result ? "result" : "review", m_now );
        std::fflush( stderr );
    }
    result = result || nowResult;
    review = review || nowReview;
}

bool App::recordStarted() const
{
    const std::string &from = m_options.m_from;
    if ( from == "result" )
        return m_screen == ScreenE::FREE && m_free.m_step == 2;
    if ( from == "review" )
        return m_screen == ScreenE::REVIEW;
    if ( from == "detail" )
        return m_screen == ScreenE::REVIEW && m_reviewPick >= 0;
    if ( from.rfind( "game:", 0 ) == 0 )
    {
        // The n-th game of the list has been dealt (the games before it are played at the same pace, unseen).
        const int games = std::atoi( from.c_str() + 5 ) - 1;
        return m_screen == ScreenE::FREE && m_free.m_step < 2 && m_free.m_round.m_games >= games;
    }
    if ( from == "ask" )
        return m_screen == ScreenE::FREE && m_free.m_step == 1 && m_free.m_asking;
    if ( from == "tip" )
        return m_screen == ScreenE::FREE && m_free.m_step == 1 && m_free.m_tip.has_value();
    return true;
}

bool App::recordDone() const
{
    const std::string &until = m_options.m_until;
    if ( until.rfind( "result:", 0 ) == 0 )
    {
        // A free game's result has been on the screen for so many seconds.
        const double wait = std::atof( until.c_str() + 7 );
        return m_screen == ScreenE::FREE && m_free.m_step == 2 && m_free.m_resultAt >= 0.0 &&
               m_now - m_free.m_resultAt >= wait;
    }
    if ( until.rfind( "detail:", 0 ) == 0 )
    {
        // A review's moment has been open for so many seconds.
        static double since = -1.0;
        if ( m_screen != ScreenE::REVIEW || m_reviewPick < 0 )
            return false;
        since = since < 0.0 ? m_now : since;
        return m_now - since >= std::atof( until.c_str() + 7 );
    }
    return false;
}

} // namespace app
