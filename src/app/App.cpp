/** @file App.cpp
 *  @brief The screens of the trainer.
 *  @author DokoCount
 */
#include "app/App.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

#if defined( __ANDROID__ )
#include <android_native_app_glue.h>
extern "C" struct android_app *GetAndroidApp( void );
#endif

namespace app
{

namespace
{

/** The lessons on the course map, in their order. */
const std::vector<std::string> MapOrder = { "A0", "A1", "A2", "A3", "K1", "A4", "A5" };

/** Lessons whose screens come in a later phase. */
const std::vector<std::string> Later = { "A4", "A5" };

constexpr float TableTop    = 110.0f; ///< the top of the table area
constexpr float TableBottom = 700.0f; ///< its bottom
constexpr float RightPause  = 0.7;    ///< seconds a right answer is shown before going on

/** @brief Tasks per session of a lesson (about two to four minutes).
 *  @param[in] lesson the lesson
 *  @return the number of tasks
 */
int sessionLength( const std::string &lesson )
{
    if ( lesson == "A0" )
        return 1;
    if ( lesson == "A3" || lesson == "A4" || lesson == "A5" )
        return 6;
    return 12;
}

/** @brief Whether a lesson's screens are not built yet.
 *  @param[in] id the lesson
 *  @return true for later lessons
 */
bool later( const std::string &id )
{
    return std::find( Later.begin(), Later.end(), id ) != Later.end();
}

/** @brief The progress file in the user's folder.
 *  @return its path
 */
std::string defaultProfile()
{
#if defined( __ANDROID__ )
    return std::string( GetAndroidApp()->activity->internalDataPath ) + "/progress.json";
#else
    const char *base = std::getenv( "APPDATA" );
    std::string dir  = std::string( base ? base : "." ) + "/DokoCount";
    std::error_code ignored;
    std::filesystem::create_directories( dir, ignored );
    return dir + "/progress.json";
#endif
}

} // namespace

App::App( Ui &ui, const OptionsT &options )
    : m_ui( ui ), m_options( options ), m_course( m_progress ), m_auto( trainer::LearnerProfileT(), 7 )
{
    m_path = options.m_profile.empty() ? defaultProfile() : options.m_profile;
    std::ifstream in( m_path, std::ios::binary );
    if ( in )
    {
        std::stringstream text;
        text << in.rdbuf();
        trainer::loadProgress( text.str(), m_progress );
    }
    m_ui.setSound( m_progress.m_choices.count( "sound" ) == 0 || m_progress.m_choices[ "sound" ] != "off" );
    m_seed = static_cast<std::uint64_t>( std::time( nullptr ) );
    if ( m_options.m_autoplay )
    {
        trainer::LearnerProfileT strong;
        strong.m_value   = 0.9;
        strong.m_pattern = 0.85;
        strong.m_memory  = 0.9;
        strong.m_deck    = 0.85;
        strong.m_learn   = 0.05;
        strong.m_speed   = 0.6;
        m_auto           = trainer::SimLearner( strong, 11 );
        m_seed           = 1;
    }
    if ( !m_options.m_lesson.empty() && trainer::findLesson( m_options.m_lesson ) )
        startSession( m_options.m_lesson );
}

int App::today()
{
    return static_cast<int>( std::time( nullptr ) / 86400 );
}

void App::save() const
{
    std::ofstream out( m_path, std::ios::binary | std::ios::trunc );
    out << trainer::saveProgress( m_progress );
}

bool App::frame()
{
    static long frames = 0;
    m_now              = m_options.m_autoplay ? ++frames / 60.0 : GetTime();
    m_ui.beginFrame();
    if ( IsKeyPressed( KEY_BACK ) || IsKeyPressed( KEY_ESCAPE ) )
    {
        if ( m_screen == ScreenE::HOME )
            m_quit = true;
        else
            m_screen = ScreenE::HOME;
    }

    BeginDrawing();
    ClearBackground( colours::FeltDark );
    BeginMode2D( m_ui.camera() );
    DrawRectangle( 0, 0, static_cast<int>( CanvasW ), static_cast<int>( CanvasH ), colours::Felt );
    switch ( m_screen )
    {
    case ScreenE::HOME: home(); break;
    case ScreenE::SETTINGS: settings(); break;
    case ScreenE::SESSION: session(); break;
    case ScreenE::RESULT: result(); break;
    }
    EndMode2D();
    return !m_quit;
}

std::string App::status( const std::string &id ) const
{
    if ( later( id ) )
        return m_ui.text( "status.soon" );
    if ( !m_course.unlocked( id ) )
        return m_ui.text( "status.locked" );
    if ( m_course.mastered( id ) )
        return m_ui.text( "status.mastered" );
    const trainer::LessonStateT s = m_course.state( id );
    if ( s.m_testing )
        return m_ui.text( "status.testing" );
    if ( s.m_tasks == 0 )
        return m_ui.text( "status.new" );
    const trainer::LessonT *lesson = trainer::findLesson( id );
    return m_ui.text( "status.rung", { std::to_string( s.m_rung + 1 ), std::to_string( lesson->m_rungs.size() ) } );
}

void App::home()
{
    m_ui.draw( m_ui.text( "app.title" ), CanvasW * 0.5f, 40.0f, 72.0f, colours::Gold, AlignE::CENTRE );
    m_ui.draw( m_ui.text( "app.subtitle" ), CanvasW * 0.5f, 120.0f, 30.0f, colours::Soft, AlignE::CENTRE );
    float y = 190.0f;
    std::string next; // the lesson the autoplay takes
    for ( const std::string &id : MapOrder )
    {
        const bool open = m_course.unlocked( id ) && !later( id );
        const Rectangle row = { 40.0f, y, CanvasW - 80.0f, 118.0f };
        const bool done     = m_course.mastered( id );
        DrawRectangleRounded( row, 0.18f, 8, open ? Fade( colours::Paper, done ? 0.75f : 0.95f ) : Fade( colours::Paper, 0.25f ) );
        m_ui.draw( m_ui.text( "lesson." + id ), row.x + 24, row.y + 14, 42.0f, colours::Ink );
        m_ui.draw( m_ui.text( "lesson." + id + ".about" ), row.x + 24, row.y + 66, 26.0f, Fade( colours::Ink, 0.75f ) );
        m_ui.draw( status( id ), row.x + row.width - 20, row.y + 22, 26.0f, done ? Color{ 40, 120, 60, 255 } : colours::Ink,
                   AlignE::RIGHT );
        if ( open && m_ui.tapped( row ) )
            startSession( id );
        if ( open && !done && next.empty() )
            next = id;
        y += 132.0f;
    }
    if ( m_ui.button( { 40.0f, 1150.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "ui.settings" ), 38.0f ) )
        m_screen = ScreenE::SETTINGS;

    if ( m_options.m_autoplay && m_now > m_autoAt )
    {
        if ( next.empty() )
            m_autoDone = true;
        else
            startSession( next );
        m_autoAt = m_now + 0.1;
    }
}

void App::settings()
{
    m_ui.draw( m_ui.text( "ui.settings" ), CanvasW * 0.5f, 60.0f, 60.0f, colours::Gold, AlignE::CENTRE );
    doko::RulesT &rules = m_progress.m_rules;
    if ( m_ui.button( { 40.0f, 200.0f, CanvasW - 80.0f, 100.0f },
                      m_ui.text( rules.m_nines ? "set.nines.on" : "set.nines.off" ), 34.0f ) )
    {
        rules.m_nines = !rules.m_nines;
        save();
    }
    if ( m_ui.button( { 40.0f, 330.0f, CanvasW - 80.0f, 100.0f },
                      m_ui.text( m_ui.soundOn() ? "set.sound.on" : "set.sound.off" ), 34.0f ) )
    {
        m_ui.setSound( !m_ui.soundOn() );
        m_progress.m_choices[ "sound" ] = m_ui.soundOn() ? "on" : "off";
        save();
    }
    m_ui.drawWrapped( m_ui.text( "set.note" ), 60.0f, 470.0f, CanvasW - 120.0f, 30.0f, colours::Soft );
    if ( m_ui.button( { 40.0f, 1150.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = ScreenE::HOME;
}

void App::startSession( const std::string &lesson )
{
    m_session          = SessionT();
    m_session.m_lesson = lesson;
    m_session.m_total  = sessionLength( lesson );
    m_screen           = ScreenE::SESSION;
    startTask();
}

void App::startTask()
{
    SessionT &s   = m_session;
    s.m_task      = m_course.next( s.m_lesson, m_seed++ );
    s.m_step      = 0;
    s.m_question  = 0;
    s.m_answers.clear();
    s.m_seconds.clear();
    s.m_entry.clear();
    s.m_pile      = 0;
    s.m_taskStart = m_now;
    s.m_shownAt   = m_now;
    s.m_phase     = PhaseE::SHOW;
    if ( m_options.m_autoplay )
    {
        double                       seconds = 0.0;
        std::vector<trainer::ErrorE> made;
        s.m_autoAnswers = m_auto.answer( s.m_task, seconds, made );
    }
    if ( !sequenceStep() )
        advance(); // a single card or trick: ask at once
}

bool App::sequenceStep() const
{
    const trainer::TaskT &t = m_session.m_task;
    if ( m_session.m_step >= static_cast<int>( t.m_steps.size() ) )
        return false;
    const bool sums = t.m_type == trainer::TaskTypeE::RUNNING_SUM || t.m_type == trainer::TaskTypeE::SIDE_SUM ||
                      t.m_type == trainer::TaskTypeE::WATCH_GAME || t.m_type == trainer::TaskTypeE::PLACEMENT;
    return sums && t.m_steps[ m_session.m_step ].m_counted;
}

void App::advance()
{
    SessionT             &s = m_session;
    const trainer::TaskT &t = s.m_task;
    // A question at this step?
    if ( s.m_question < static_cast<int>( t.m_questions.size() ) && t.m_questions[ s.m_question ].m_afterStep == s.m_step )
    {
        s.m_phase   = PhaseE::ASK;
        s.m_entry.clear();
        s.m_askedAt = m_now;
        s.m_shownAt = m_now;
        return;
    }
    // Else the next step, or the end of the task.
    ++s.m_step;
    if ( s.m_step >= static_cast<int>( t.m_steps.size() ) )
    {
        finishTask();
        return;
    }
    s.m_phase   = PhaseE::SHOW;
    s.m_shownAt = m_now;
    if ( !sequenceStep() )
        advance();
}

void App::answer( int value )
{
    SessionT                 &s = m_session;
    const trainer::QuestionT &q = s.m_task.m_questions[ s.m_question ];
    s.m_answers.push_back( value );
    s.m_seconds.push_back( m_now - s.m_askedAt );
    s.m_lastRight = value == q.m_answer;
    s.m_explain.clear();
    if ( !s.m_lastRight )
    {
        const trainer::ErrorE error = trainer::classify( s.m_task, s.m_question, value );
        s.m_explain                 = m_ui.text( "err." + trainer::errorKey( error ) );
        m_ui.soundWrong();
    }
    else
        m_ui.soundRight();
    s.m_phase   = PhaseE::FEEDBACK;
    s.m_shownAt = m_now;
}

void App::finishTask()
{
    SessionT &s       = m_session;
    double    seconds = m_now - s.m_taskStart;
    bool      right   = true;
    for ( size_t i = 0; i < s.m_answers.size(); ++i )
        right = right && s.m_answers[ i ] == s.m_task.m_questions[ i ].m_answer;
    if ( s.m_task.m_type == trainer::TaskTypeE::PLACEMENT )
    {
        const int skipped = m_course.place( s.m_task, s.m_answers, s.m_seconds );
        s.m_messages.push_back( m_ui.text( "msg.placed", { std::to_string( skipped ) } ) );
    }
    else
    {
        const trainer::FeedbackT f = m_course.submit( s.m_task, s.m_answers, seconds, today() );
        if ( f.m_testStarted )
            s.m_messages.push_back( m_ui.text( "msg.test" ) );
        if ( f.m_passed )
            s.m_messages.push_back( m_ui.text( "msg.passed" ) );
        if ( f.m_failed )
            s.m_messages.push_back( m_ui.text( "msg.failed" ) );
        if ( f.m_harder )
            s.m_messages.push_back( m_ui.text( "msg.harder" ) );
    }
    save();
    ++s.m_done;
    s.m_right += right ? 1 : 0;
    // A passed test ends the session; so does its end.
    const bool passed = std::find( s.m_messages.begin(), s.m_messages.end(), m_ui.text( "msg.passed" ) ) != s.m_messages.end();
    if ( s.m_done >= s.m_total || passed )
        m_screen = ScreenE::RESULT;
    else
        startTask();
}

std::vector<Rectangle> App::cardBoxes( int count ) const
{
    std::vector<Rectangle> boxes;
    if ( count <= 0 )
        return boxes;
    const float w     = count == 1 ? 250.0f : count == 2 ? 230.0f : 156.0f;
    const float h     = w * CardRatio;
    const float gap   = count <= 2 ? 40.0f : 12.0f;
    const float total = count * w + ( count - 1 ) * gap;
    const float y     = TableTop + ( TableBottom - TableTop - h ) * 0.45f;
    for ( int i = 0; i < count; ++i )
        boxes.push_back( { ( CanvasW - total ) * 0.5f + i * ( w + gap ), y, w, h } );
    return boxes;
}

std::string App::answerText( const trainer::QuestionT &q, int value ) const
{
    if ( q.m_kind == trainer::AnswerE::NUMBER || value < 0 || value >= static_cast<int>( q.m_choices.size() ) )
        return std::to_string( value );
    const std::string &choice = q.m_choices[ value ];
    if ( const std::optional<doko::Card> card = doko::parseCard( choice ) )
    {
        static const char *suits[] = { "Kreuz", "Pik", "Herz", "Karo" };
        static const char *ranks[] = { "Neun", "Bube", "Dame", "König", "Zehn", "Ass" };
        return std::string( suits[ static_cast<int>( card->m_suit ) ] ) + "-" + ranks[ static_cast<int>( card->m_rank ) ];
    }
    return m_ui.text( choice );
}

bool App::drawTable( bool tapToTurn )
{
    const SessionT       &s = m_session;
    const trainer::TaskT &t = s.m_task;
    if ( s.m_step >= static_cast<int>( t.m_steps.size() ) )
        return false;
    const trainer::StepT &step  = t.m_steps[ s.m_step ];
    const auto            boxes = cardBoxes( static_cast<int>( step.m_cards.size() ) );
    for ( size_t i = 0; i < step.m_cards.size(); ++i )
        m_ui.drawCard( step.m_cards[ i ], boxes[ i ] );
    if ( step.m_cards.empty() )
    {
        // A deck question: a small fanned pack.
        for ( int i = 0; i < 5; ++i )
            m_ui.drawBack( { 250.0f + i * 22.0f, 230.0f + i * 6.0f, 170.0f, 170.0f * CardRatio } );
    }

    // The pile of turned tricks (running totals).
    if ( s.m_pile > 0 )
    {
        for ( int i = 0; i < std::min( s.m_pile, 6 ); ++i )
            m_ui.drawBack( { 560.0f + i * 3.0f, 520.0f - i * 4.0f, 110.0f, 110.0f * CardRatio } );
        m_ui.draw( m_ui.text( "ui.pile", { std::to_string( s.m_pile ) } ), CanvasW - 30.0f, TableBottom - 20.0f, 24.0f,
                   colours::Soft, AlignE::RIGHT );
    }

    // Aids.
    if ( t.m_showTable && t.m_lesson == "A1" )
        m_ui.draw( m_ui.text( "ui.table" ), CanvasW * 0.5f, TableBottom - 30.0f, 30.0f, colours::Gold, AlignE::CENTRE );
    if ( t.m_showTable && t.m_lesson == "K1" )
    {
        m_ui.draw( m_ui.text( "ui.trumps" ), 30.0f, TableBottom - 130.0f, 24.0f, colours::Soft );
        const std::vector<doko::Card> order = doko::trumpOrder( doko::GameTypeE::NORMAL, t.m_rules );
        const float                   w     = std::min( 60.0f, ( CanvasW - 60.0f ) / order.size() - 4.0f );
        for ( size_t i = 0; i < order.size(); ++i )
            m_ui.drawCorner( order[ i ], { 30.0f + i * ( w + 4.0f ), TableBottom - 96.0f, w, w * 1.6f } );
    }

    if ( tapToTurn && !boxes.empty() )
    {
        Rectangle all = boxes.front();
        all.width     = boxes.back().x + boxes.back().width - all.x;
        m_ui.draw( m_ui.text( "ui.tap_trick" ), CanvasW * 0.5f, TableBottom + 30.0f, 34.0f, colours::Light, AlignE::CENTRE );
        return m_ui.tapped( all );
    }
    return false;
}

void App::drawInput()
{
    SessionT                 &s = m_session;
    const trainer::QuestionT &q = s.m_task.m_questions[ s.m_question ];
    const trainer::StepT     &step = s.m_task.m_steps[ s.m_step ];
    std::string               prompt = m_ui.text( q.m_prompt, { m_ui.text( "party." + std::to_string( q.m_param ) ) } );
    if ( q.m_prompt == "q.group_count" )
        prompt = m_ui.text( "q.group_count." + std::to_string( q.m_param ) );
    m_ui.drawWrapped( prompt, CanvasW * 0.5f, 720.0f, CanvasW - 60.0f, 40.0f, colours::Light, AlignE::CENTRE );

    if ( q.m_kind == trainer::AnswerE::CHOICE )
    {
        const bool cards = !q.m_choices.empty() && doko::parseCard( q.m_choices[ 0 ] ).has_value();
        if ( cards )
        {
            const auto boxes = cardBoxes( static_cast<int>( step.m_cards.size() ) );
            for ( size_t i = 0; i < boxes.size(); ++i )
                if ( m_ui.tapped( boxes[ i ] ) )
                {
                    answer( static_cast<int>( i ) );
                    return;
                }
            m_ui.draw( "Karte antippen", CanvasW * 0.5f, 830.0f, 30.0f, colours::Soft, AlignE::CENTRE );
            return;
        }
        for ( size_t i = 0; i < q.m_choices.size(); ++i )
            if ( m_ui.button( { 60.0f, 830.0f + i * 100.0f, CanvasW - 120.0f, 84.0f }, m_ui.text( q.m_choices[ i ] ), 38.0f ) )
            {
                answer( static_cast<int>( i ) );
                return;
            }
        return;
    }

    // The number pad, and the keyboard on Windows.
    DrawRectangleRounded( { 200.0f, 815.0f, 320.0f, 88.0f }, 0.2f, 8, colours::Paper );
    m_ui.draw( s.m_entry.empty() ? "_" : s.m_entry, CanvasW * 0.5f, 826.0f, 64.0f, colours::Ink, AlignE::CENTRE );
    const char *keys[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "<", "0", "OK" };
    for ( int i = 0; i < 12; ++i )
    {
        const Rectangle box = { 40.0f + ( i % 3 ) * 220.0f, 925.0f + ( i / 3 ) * 86.0f, 200.0f, 74.0f };
        const bool      ok  = i == 11;
        if ( m_ui.button( box, keys[ i ], 44.0f, !ok || !s.m_entry.empty(), ok ? colours::Gold : colours::Paper ) )
        {
            if ( ok )
            {
                answer( std::stoi( s.m_entry ) );
                return;
            }
            if ( i == 9 )
            {
                if ( !s.m_entry.empty() )
                    s.m_entry.pop_back();
            }
            else if ( s.m_entry.size() < 3 )
                s.m_entry += keys[ i ];
        }
    }
    for ( int c = GetCharPressed(); c > 0; c = GetCharPressed() )
        if ( c >= '0' && c <= '9' && s.m_entry.size() < 3 )
            s.m_entry += static_cast<char>( c );
    if ( IsKeyPressed( KEY_BACKSPACE ) && !s.m_entry.empty() )
        s.m_entry.pop_back();
    if ( ( IsKeyPressed( KEY_ENTER ) || IsKeyPressed( KEY_KP_ENTER ) ) && !s.m_entry.empty() )
        answer( std::stoi( s.m_entry ) );
}

void App::session()
{
    SessionT &s = m_session;
    // The top bar.
    DrawRectangle( 0, 0, static_cast<int>( CanvasW ), 96, colours::FeltDark );
    if ( m_ui.button( { 16.0f, 16.0f, 64.0f, 64.0f }, "<", 40.0f ) )
    {
        m_screen = ScreenE::HOME;
        return;
    }
    m_ui.draw( m_ui.text( "lesson." + s.m_lesson ), 100.0f, 14.0f, 38.0f, colours::Light );
    m_ui.draw( m_ui.text( "ui.task", { std::to_string( s.m_done + 1 ), std::to_string( s.m_total ) } ), 100.0f, 56.0f,
               26.0f, colours::Soft );
    if ( s.m_task.m_test )
        m_ui.draw( m_ui.text( "status.testing" ), CanvasW - 24.0f, 30.0f, 30.0f, colours::Gold, AlignE::RIGHT );

    const bool turnable = s.m_phase == PhaseE::SHOW && sequenceStep();
    const bool turned   = drawTable( turnable );
    const bool autoNow  = m_options.m_autoplay && m_now > m_autoAt;
    if ( turnable && ( turned || autoNow ) )
    {
        m_ui.soundCard();
        ++s.m_pile;
        m_autoAt = m_now + 0.05;
        advance();
        return;
    }
    if ( s.m_phase == PhaseE::ASK )
    {
        if ( autoNow )
        {
            m_autoAt = m_now + 0.05;
            answer( s.m_autoAnswers[ s.m_question ] );
            return;
        }
        drawInput();
        return;
    }
    if ( s.m_phase == PhaseE::FEEDBACK )
    {
        const trainer::QuestionT &q = s.m_task.m_questions[ s.m_question ];
        if ( s.m_lastRight )
        {
            m_ui.draw( m_ui.text( "ui.right" ), CanvasW * 0.5f, 760.0f, 64.0f, colours::Good, AlignE::CENTRE );
            if ( m_now - s.m_shownAt > ( m_options.m_autoplay ? 0.05 : RightPause ) || m_ui.released() )
            {
                ++s.m_question;
                advance();
            }
            return;
        }
        m_ui.draw( m_ui.text( "ui.answer", { answerText( q, q.m_answer ) } ), CanvasW * 0.5f, 740.0f, 50.0f, colours::Bad,
                   AlignE::CENTRE );
        m_ui.drawWrapped( s.m_explain, CanvasW * 0.5f, 820.0f, CanvasW - 80.0f, 34.0f, colours::Light, AlignE::CENTRE );
        if ( m_ui.button( { 160.0f, 1100.0f, 400.0f, 100.0f }, m_ui.text( "ui.continue" ), 42.0f ) || autoNow )
        {
            m_autoAt = m_now + 0.05;
            ++s.m_question;
            advance();
        }
    }
}

void App::result()
{
    const SessionT &s      = m_session;
    const int       points = trainer::sessionPoints( s.m_right, s.m_done );
    const int       level  = trainer::winLevel( points );
    m_ui.draw( m_ui.text( "lesson." + s.m_lesson ), CanvasW * 0.5f, 80.0f, 48.0f, colours::Soft, AlignE::CENTRE );
    if ( s.m_lesson != "A0" )
    {
        m_ui.draw( m_ui.text( "result.points", { std::to_string( points ) } ), CanvasW * 0.5f, 220.0f, 58.0f,
                   colours::Light, AlignE::CENTRE );
        m_ui.draw( m_ui.text( "win." + std::to_string( level ) ), CanvasW * 0.5f, 310.0f, 64.0f,
                   level > 0 ? colours::Gold : colours::Bad, AlignE::CENTRE );
    }
    float y = 460.0f;
    for ( const std::string &m : s.m_messages )
        y += m_ui.drawWrapped( m, CanvasW * 0.5f, y, CanvasW - 80.0f, 36.0f, colours::Light, AlignE::CENTRE ) + 16.0f;

    const bool more = s.m_lesson != "A0" && !m_course.mastered( s.m_lesson );
    if ( more && m_ui.button( { 60.0f, 1010.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "ui.continue" ), 40.0f ) )
        startSession( s.m_lesson );
    if ( m_ui.button( { 60.0f, 1130.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "ui.back" ), 40.0f ) ||
         ( m_options.m_autoplay && m_now > m_autoAt ) )
    {
        m_screen = ScreenE::HOME;
        m_autoAt = m_now + 0.1;
    }
}

} // namespace app
