/** @file Lesson.cpp
 *  @brief The screens of a session in the look of 1.4 (docs/PLAN_1.4.md section 4, the mockup's frame „Lektion“):
 *         the head with the progress band, the stage with the cards, tricks, the hand or the table, the answer panel
 *         at the right (in portrait below the stage) with the question, the entry or the choices and the main action,
 *         the feedback in mint or amber, the intro, the recount, a played game, and the result of a session.
 *
 *  The flow of a session (startTask(), advance(), answer(), finishTask()) is in App.cpp and unchanged; the autoplay
 *  acts at the same moments as before, so pictures and recordings after a fixed number of frames show the same
 *  places.
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include "trainer_core/Basics.h"
#include "trainer_core/Play.h"

#include "doko_core/Bot.h"

#include <algorithm>
#include <cmath>
#include <ctime>

namespace app
{

namespace
{

constexpr double RightPause = 0.7;                       ///< seconds a right answer is shown before going on
constexpr Color  Dimmed     = { 158, 158, 158, 255 };    ///< a card not chosen, or not to be played (62 %)
constexpr Color  GoldGround = { 237, 187, 76, 51 };      ///< a gold-tinted ground (a tag of the counted side)

/** The sizes of the session's screens in one orientation. */
struct LookT
{
    float m_pad;         ///< the answer panel's inner margin
    float m_question;    ///< the question's height (Fraunces)
    float m_questionMin; ///< the least it shrinks to when the panel is full
    float m_body;        ///< running text in the panel
    float m_small;       ///< secondary text
    float m_heading;     ///< small headings in capitals
    float m_chip;        ///< a chip's height in the panel (its text is half of it)
    float m_pill;        ///< a pill's height
    float m_key;         ///< a number key's diameter
    float m_keyMin;      ///< the least it shrinks to
    float m_field;       ///< the number field's height
    float m_tile;        ///< a choice tile's height
    float m_tileMin;     ///< the least it shrinks to
    float m_tileText;    ///< a choice tile's text
    float m_stageText;   ///< text on the stage (situations, the hand's line)
    float m_stageChip;   ///< a chip's height on the stage
};

/** @brief The sizes for an orientation.
 *  @param[in] wide the landscape canvas
 *  @return the sizes: landscape as in the mockup, portrait a fifth or so larger (the canvas is 720 wide)
 */
LookT lookOf( bool wide )
{
    if ( wide )
        return { 22.0f, 28.0f, 22.0f, 20.0f, 17.0f, 15.0f, 40.0f, 56.0f, 72.0f, 54.0f, 62.0f, 54.0f, 48.0f, 20.0f,
                 20.0f, 34.0f };
    return { 28.0f, 34.0f, 26.0f, 24.0f, 21.0f, 18.0f, 50.0f, 68.0f, 92.0f, 66.0f, 76.0f, 70.0f, 56.0f, 24.0f, 24.0f,
             40.0f };
}

/** @brief Whether a question's choices are cards.
 *  @param[in] q the question
 *  @return true when its first choice is a card's code
 */
bool isCardChoice( const trainer::QuestionT &q )
{
    return !q.m_choices.empty() && doko::parseCard( q.m_choices[ 0 ] ).has_value();
}

/** @brief Draws a card turned about its middle with a rim in any colour.
 *  @param[in] ui the drawing
 *  @param[in] card the card
 *  @param[in] box where it lies before it is turned
 *  @param[in] degrees how far it is turned, clockwise
 *  @param[in] tint the card's tint (WHITE: as it is)
 *  @param[in] rim the rim's colour
 *  @param[in] width the rim's thickness, 0 for none
 */
void cardAt( const Ui &ui, doko::Card card, Rectangle box, float degrees, Color tint, Color rim, float width )
{
    ui.turn( { box.x + box.width * 0.5f, box.y + box.height * 0.5f }, degrees );
    const Rectangle local = { -box.width * 0.5f, -box.height * 0.5f, box.width, box.height };
    ui.drawCard( card, local, tint );
    if ( width > 0.0f )
        DrawRectangleRoundedLinesEx( { local.x - width, local.y - width, local.width + 2.0f * width,
                                       local.height + 2.0f * width },
                                     0.09f, 8, width, rim );
    ui.unturn();
}

/** @brief A piece of the panel's column: a heading.
 *  @param[in] text the heading (in capitals)
 *  @param[in] size its height
 *  @param[in] colour its colour
 *  @return the piece
 */
PieceT headingPiece( const std::string &text, float size, Color colour = theme::GoldText )
{
    PieceT p;
    p.m_kind   = PieceT::KindE::HEADING;
    p.m_text   = text;
    p.m_size   = size;
    p.m_colour = colour;
    p.m_gap    = size * 0.8f;
    return p;
}

/** @brief A piece of the panel's column: a text.
 *  @param[in] text the text
 *  @param[in] size its height
 *  @param[in] colour its colour
 *  @param[in] font its font
 *  @param[in] min the least size it may shrink to (0: none)
 *  @param[in] gap the space below it
 *  @return the piece
 */
PieceT textPiece( const std::string &text, float size, Color colour, FontE font = FontE::TEXT, float min = 0.0f,
                  float gap = 12.0f )
{
    PieceT p;
    p.m_text   = text;
    p.m_size   = size;
    p.m_colour = colour;
    p.m_font   = font;
    p.m_min    = min;
    p.m_gap    = gap;
    return p;
}

/** @brief A piece of the panel's column: a chip.
 *  @param[in] text its text
 *  @param[in] height its height
 *  @param[in] kind its look
 *  @param[in] icon its icon
 *  @return the piece
 */
PieceT chipPiece( const std::string &text, float height, ChipE kind, IconE icon = IconE::NONE )
{
    PieceT p;
    p.m_kind = PieceT::KindE::CHIP;
    p.m_text = text;
    p.m_size = height;
    p.m_chip = kind;
    p.m_icon = icon;
    p.m_gap  = 14.0f;
    return p;
}

/** @brief A wrong answer to a question, for pictures of the amber feedback (--screen holdwrong).
 *  @param[in] q the question
 *  @return a number off by one, another choice, or another set of marks
 */
int wrongAnswer( const trainer::QuestionT &q )
{
    const int n = std::max<int>( 1, static_cast<int>( q.m_choices.size() ) );
    switch ( q.m_kind )
    {
    case trainer::AnswerE::NUMBER: return q.m_answer + 1;
    case trainer::AnswerE::GRID: return q.m_answer ^ 1;
    default:
        for ( int i = 0; i < n; ++i )
            if ( !trainer::isRight( q, i ) )
                return i;
        return ( q.m_answer + 1 ) % n;
    }
}

} // namespace

bool countQuestion( const trainer::QuestionT &q )
{
    return q.m_prompt == "q.running_sum" || q.m_prompt == "q.placement_sum" || q.m_prompt == "q.side_sum" ||
           q.m_prompt == "q.watch" || q.m_prompt == "q.watch_now" || q.m_prompt == "q.opp_points" ||
           q.m_prompt == "q.missing" || q.m_prompt == "q.threshold" || q.m_prompt == "q.solo_left";
}

LessonLayoutT App::sessionLayout() const
{
    LessonLayoutT   l = lessonLayout( m_ui.fit() );
    const SessionT &s = m_session;
    if ( l.m_wide || m_screen != ScreenE::SESSION )
        return l;
    // Portrait: while the player plays (the table and the hand) or recounts (a row per trick), the panel holds only a
    // few lines and the stage takes the room.
    const bool playing = s.m_game && s.m_phase == PhaseE::PLAY;
    if ( playing || s.m_phase == PhaseE::RECOUNT )
    {
        const float panelH = playing ? 434.0f : 266.0f;
        const float bottom = l.m_intro.m_y + l.m_intro.m_h;
        l.m_panel          = { l.m_stage.m_x, bottom - panelH, l.m_stage.m_w, panelH };
        l.m_stage.m_h      = l.m_panel.m_y - 16.0f - l.m_stage.m_y;
    }
    return l;
}

std::string App::sessionLine() const
{
    const SessionT &s = m_session;
    switch ( s.m_kind )
    {
    case KindE::PROBE: return m_ui.text( "session.probe.line" );
    case KindE::DAILY: return m_ui.text( "session.daily.line" );
    case KindE::PUZZLE: return m_ui.text( "session.puzzle.line" );
    case KindE::REPEAT: return m_ui.text( "session.repeat.line" );
    case KindE::MISTAKES: return m_ui.text( "session.mine.line" );
    case KindE::DRILL: return m_ui.text( "home.drill.sub", { m_ui.text( "drill." + s.m_drill ) } );
    default: return m_ui.text( "lesson." + s.m_lesson + ".about" );
    }
}

bool App::lessonHead( const LessonLayoutT &l, bool band )
{
    const SessionT &s    = m_session;
    const bool      wide = l.m_wide;
    if ( m_ui.toolButton( middleOf( l.m_back ), IconE::CHEVRON_LEFT, "", false, l.m_back.m_w ) )
    {
        // Like Esc and B: a session in progress asks first.
        goBack();
        return true;
    }
    const std::string title = sessionTitle();
    const float       size  = wide ? 22.0f : 28.0f;
    m_ui.draw( title, l.m_title.m_x, l.m_title.m_y + 2.0f, m_ui.fitted( title, size, l.m_title.m_w, FontE::SEMIBOLD ),
               theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
    const std::string line  = sessionLine();
    const float       small = wide ? 16.0f : 20.0f;
    m_ui.draw( line, l.m_title.m_x, l.m_title.m_y + size * 1.25f + 4.0f, m_ui.fitted( line, small, l.m_title.m_w ),
               theme::Soft );
    if ( !band )
        return false;
    // One segment per task: mint right, amber not right, gold the one now, faint those to come.
    std::vector<BandE> parts;
    const int questions = static_cast<int>( s.m_task.m_questions.size() );
    if ( s.m_total == 1 && questions > 1 && s.m_done == 0 )
    {
        // A session of one task with many questions (the placement, the game of the day): a segment per question.
        for ( int i = 0; i < questions; ++i )
            parts.push_back( i < static_cast<int>( s.m_answers.size() )
                                 ? ( trainer::isRight( s.m_task.m_questions[ i ], s.m_answers[ i ] ) ? BandE::RIGHT
                                                                                                    : BandE::CLOSE )
                             : i == s.m_question ? BandE::CURRENT
                                                 : BandE::OPEN );
    }
    else
        for ( int i = 0; i < std::max( s.m_total, 1 ); ++i )
            parts.push_back( i < static_cast<int>( s.m_results.size() )
                                 ? ( s.m_results[ i ] ? BandE::RIGHT : BandE::CLOSE )
                             : i == s.m_done ? BandE::CURRENT
                                             : BandE::OPEN );
    m_ui.progressBand( rectOf( l.m_band ), parts );
    const std::string count = m_ui.text( s.m_kind == KindE::PUZZLE ? "puzzle.move" : "lesson.task",
                                         { std::to_string( std::min( s.m_done + 1, s.m_total ) ),
                                           std::to_string( s.m_total ) } );
    const float       countSize = wide ? 17.0f : 20.0f;
    const float       right     = l.m_count.m_x + l.m_count.m_w;
    const float       cy        = l.m_count.m_y + l.m_count.m_h * 0.5f;
    m_ui.draw( count, right, cy - countSize * 0.55f, countSize, theme::Soft, AlignE::RIGHT, FontE::MEDIUM );
    if ( s.m_task.m_test )
    {
        const float h = wide ? 30.0f : 34.0f;
        m_ui.chip( right - m_ui.width( count, countSize, FontE::MEDIUM ) - 12.0f, cy - h * 0.5f,
                   m_ui.text( "lesson.test" ), IconE::TROPHY, ChipE::GOLDEN, AlignE::RIGHT, h );
    }
    return false;
}

void App::lessonHints( const LessonLayoutT &l, bool digits, bool cards )
{
    if ( !l.m_wide || !m_ui.hintsShown() )
        return;
    // What works here: A presses or plays, L1/R1 go along the hand; a number with the digits, X or the rubber deletes;
    // the choices with 1 to n; Y or R „Nachzählen“ after a count not right; B and Esc go back (asking when something
    // is under way), Start pauses.
    const SessionT &s       = m_session;
    int             choices = 0;
    bool            recount = false;
    if ( m_screen == ScreenE::SESSION && s.m_question < static_cast<int>( s.m_task.m_questions.size() ) )
    {
        const trainer::QuestionT &q = s.m_task.m_questions[ s.m_question ];
        if ( s.m_phase == PhaseE::ASK && q.m_kind != trainer::AnswerE::NUMBER )
            choices = static_cast<int>( q.m_choices.size() );
        recount = s.m_phase == PhaseE::FEEDBACK && !s.m_lastRight && countQuestion( q ) && !s.m_task.m_steps.empty() &&
                  !s.m_task.m_play;
    }
    std::vector<HintT> line;
    if ( cards )
    {
        line.push_back(
            { { PadE::A }, { m_ui.text( "key.cards" ), m_ui.text( "key.enter" ) }, m_ui.text( "hint.play" ) } );
        line.push_back( { { PadE::L1, PadE::R1 }, {}, m_ui.text( "hint.card" ) } );
    }
    else if ( digits )
    {
        line.push_back( { { PadE::A }, { m_ui.text( "key.digits" ) }, m_ui.text( "hint.digit" ) } );
        line.push_back( { { PadE::X }, { m_ui.text( "key.bksp" ) }, m_ui.text( "hint.delete" ) } );
        line.push_back( { {}, { m_ui.text( "key.enter" ) }, m_ui.text( "lesson.check" ) } );
    }
    else if ( choices > 0 )
    {
        line.push_back( { { PadE::A }, { m_ui.text( "key.choice", { std::to_string( std::min( choices, 9 ) ) } ) },
                          m_ui.text( "hint.choose" ) } );
        line.push_back( { {}, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.press" ) } );
    }
    else
        line.push_back( { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.press" ) } );
    if ( recount )
        line.push_back( { { PadE::Y }, { "R" }, m_ui.text( "hint.recount" ) } );
    if ( !cards )
        line.push_back( { {}, { m_ui.text( "key.arrows" ) }, m_ui.text( "hint.move" ) } );
    if ( m_screen == ScreenE::SESSION )
        line.push_back( { { PadE::START }, {}, m_ui.text( "hint.pause" ) } );
    line.push_back( { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "hint.back" ) } );
    m_ui.hintLine( line, l.m_hint.m_x );
}

int App::typedChoice( int count ) const
{
    for ( const char c : m_ui.typed() )
        if ( c >= '1' && c <= '9' && c - '1' < count )
            return c - '1';
    return -1;
}

void App::session()
{
    SessionT           &s = m_session;
    const LessonLayoutT l = sessionLayout();
    if ( lessonHead( l, true ) )
        return;
    // The panel's text scrolls back to the top when the phase or the question changes.
    if ( s.m_scrolled != s.m_phase || s.m_scrolledAt != s.m_question )
    {
        s.m_scroll     = 0.0f;
        s.m_scrolled   = s.m_phase;
        s.m_scrolledAt = s.m_question;
    }

    // „Meine Fehler“ for pictures: --screen minehand, mineask and minedone hold the autoplay at the hand, at the
    // question and at the explanation; --screen holdask holds any session at its question (the gamepad's pictures),
    // holdintro, holdshow and holddone at the intro, the first step shown and the first feedback, holdwrong answers
    // the first question wrong and holds at its feedback, holdrecount opens „Nachzählen“ there (pictures of 1.4).
    const std::string &hold = m_options.m_screen;
    const bool held = ( s.m_kind == KindE::MISTAKES && ( ( hold == "minehand" && s.m_phase == PhaseE::SHOW ) ||
                                                         ( hold == "mineask" && s.m_phase == PhaseE::ASK ) ||
                                                         ( hold == "minedone" && s.m_phase == PhaseE::FEEDBACK ) ) ) ||
                      ( hold == "holdask" && s.m_phase == PhaseE::ASK ) ||
                      ( hold == "holdintro" && s.m_phase == PhaseE::INTRO ) ||
                      ( hold == "holdshow" && s.m_phase == PhaseE::SHOW ) || ( hold == "holdtalk" && talkPending() ) ||
                      ( ( hold == "holddone" || hold == "holdwrong" || hold == "holdrecount" || hold == "holdterm" ) &&
                        ( s.m_phase == PhaseE::FEEDBACK || s.m_phase == PhaseE::RECOUNT ) );
    const bool autoNow = m_options.m_autoplay && m_now > m_autoAt && !held;
    if ( s.m_phase == PhaseE::INTRO )
    {
        lessonIntro( l, autoNow );
        return;
    }
    if ( s.m_phase == PhaseE::RECOUNT )
    {
        drawRecount( l );
        return;
    }
    if ( s.m_phase == PhaseE::PLAY || ( s.m_game && s.m_phase != PhaseE::SHOW ) )
    {
        playFrame( l, autoNow );
        return;
    }

    const int       tapped = drawStage( l );
    const Rectangle panel  = rectOf( l.m_panel );
    if ( s.m_phase == PhaseE::FEEDBACK )
        m_ui.feedbackGlow( panel, 22.0f, s.m_lastRight, static_cast<float>( m_now - s.m_shownAt ) );
    m_ui.glass( panel, 22.0f, GlassE::PLAIN );

    if ( s.m_phase == PhaseE::SHOW )
    {
        const trainer::StepT &step  = s.m_task.m_steps[ s.m_step ];
        const bool            turn  = turnableStep();
        const bool            timed = turn && s.m_task.m_tempoMs > 0 &&
                           ( m_now - s.m_shownAt ) * 1000.0 >= s.m_task.m_tempoMs;
        const bool act = panelShow( l.m_panel, turn );
        lessonHints( l, false, false );
        // A11: a question from the table wants its reply first; a trick that runs by itself waits as well.
        if ( talkPending() )
        {
            if ( autoNow )
            {
                s.m_talkReply = s.m_step;
                m_autoAt      = m_now + pause( 0.03, 1.5 );
            }
            return;
        }
        if ( turn && ( tapped == doko::PlayerCount || act || timed || autoNow ) )
        {
            m_ui.soundCard();
            if ( step.m_counted || s.m_task.m_type == trainer::TaskTypeE::RUNNING_SUM )
                ++s.m_pile;
            if ( step.m_reveal )
                s.m_revealed = true;
            widgetTrick( step );
            m_autoAt = m_now + pause( 0.03, 4.0 );
            advance();
            return;
        }
        // The own hand or a situation without a question: look, then go on.
        if ( !turn && ( act || autoNow ) )
        {
            m_autoAt = m_now + pause( 0.03, 1.5 );
            advance();
        }
        return;
    }
    const trainer::QuestionT &q = s.m_task.m_questions[ s.m_question ];
    if ( s.m_phase == PhaseE::ASK )
    {
        if ( autoNow )
        {
            m_autoAt = m_now + pause( 0.03, 1.5 );
            int given = s.m_question < static_cast<int>( s.m_autoAnswers.size() ) ? s.m_autoAnswers[ s.m_question ]
                                                                                   : q.m_answer;
            if ( hold == "holdwrong" || hold == "holdrecount" )
                given = wrongAnswer( q );
            answer( given );
            return;
        }
        panelAsk( l.m_panel, tapped );
        lessonHints( l, q.m_kind == trainer::AnswerE::NUMBER, false );
        return;
    }

    // Feedback.
    bool       recount = false;
    const bool go      = panelFeedback( l.m_panel, recount );
    lessonHints( l, false, false );
    if ( hold == "holdrecount" && !s.m_lastRight && countQuestion( q ) && !s.m_task.m_play )
        recount = true;
    if ( recount )
    {
        s.m_phase = PhaseE::RECOUNT;
        return;
    }
    auto next = [&]()
    {
        m_autoAt = m_now + pause( 0.03, 1.6 );
        ++s.m_question;
        advance();
    };
    if ( s.m_lastRight && s.m_explain.empty() && m_now - s.m_shownAt > ( fast() ? 0.03 : RightPause ) )
    {
        next();
        return;
    }
    if ( go || autoNow )
        next();
}

void App::lessonIntro( const LessonLayoutT &l, bool autoNow )
{
    SessionT   &s    = m_session;
    const bool  wide = l.m_wide;
    const LookT k    = lookOf( wide );
    std::vector<std::string> args;
    if ( s.m_lesson == "T4" )
    {
        const int mean = doko::DeckPoints / s.m_task.m_rules.trickCount();
        args           = { std::to_string( mean ), std::to_string( mean + 5 ), "5" };
    }
    else if ( s.m_lesson == "P9" ) // what counts depends on the deck
        args = { m_ui.text( "intro.P9.deck" + std::to_string( std::min( s.m_task.m_rung, 1 ) ) +
                            ( s.m_task.m_rules.m_nines ? "1" : "0" ) ) };
    // Spielführung: the principle of the stage the session starts at, the Einstieg its rule, P9 its convention; the
    // techniques: the technique.
    const bool        stage = s.m_lesson.rfind( "S", 0 ) == 0 || s.m_lesson.rfind( "E", 0 ) == 0 || s.m_lesson == "P9";
    const std::string key   = stage ? "intro." + s.m_lesson + "." + std::to_string( s.m_task.m_rung )
                                    : "tech." + s.m_lesson + ".intro";
    const Rectangle   box   = rectOf( l.m_intro );
    m_ui.glass( box, 26.0f, GlassE::PLAIN );
    RectT inner = inset( l.m_intro, wide ? 40.0f : 30.0f, wide ? 30.0f : 28.0f );
    // The main action at the foot, in the middle.
    const RectT foot   = takeBottom( inner, k.m_pill, 20.0f );
    const float pillW  = std::min( foot.m_w, wide ? 340.0f : foot.m_w );
    const RectT action = { foot.m_x + ( foot.m_w - pillW ) * 0.5f, foot.m_y, pillW, foot.m_h };
    // Landscape: the stage's ring (or the technique's sign) at the left, the text right of it.
    const trainer::LessonT *lesson = trainer::findLesson( s.m_lesson );
    const int   rungs = lesson ? static_cast<int>( lesson->m_rungs.size() ) : 1;
    const int   rung  = std::min( s.m_task.m_rung + 1, rungs );
    const float ringR = wide ? 58.0f : 46.0f;
    RectT       text  = inner;
    Vector2     ring  = { inner.m_x + ringR, inner.m_y + ringR + 4.0f };
    if ( wide )
    {
        text.m_x += 2.0f * ringR + 40.0f;
        text.m_w -= 2.0f * ringR + 40.0f;
        text.m_w = std::min( text.m_w, 860.0f );
    }
    else
    {
        ring = { inner.m_x + inner.m_w - ringR, inner.m_y + ringR };
    }
    if ( stage )
        m_ui.progressRing( ring, ringR, static_cast<float>( rung ) / rungs,
                           std::to_string( rung ) + "/" + std::to_string( rungs ) );
    else
    {
        DrawCircleV( ring, ringR, GoldGround );
        DrawRing( ring, ringR - 1.0f, ringR, 0.0f, 360.0f, 64, theme::Line );
        m_ui.icon( IconE::BULB, ring, ringR * 0.95f, theme::GoldText );
    }
    std::vector<PieceT> pieces;
    pieces.push_back( headingPiece( m_ui.text( "lesson.heading.intro" ), k.m_heading ) );
    PieceT title = textPiece( stage ? m_ui.text( "status.rung", { std::to_string( rung ), std::to_string( rungs ) } )
                                    : sessionTitle(),
                              wide ? 34.0f : 36.0f, theme::TitleGold, FontE::TITLE, 0.0f, 18.0f );
    if ( !wide )
    {
        // Portrait: the title beside the ring.
        text.m_w -= 2.0f * ringR + 16.0f;
        pieces.push_back( title );
        drawColumn( { text.m_x, text.m_y, text.m_w, 2.0f * ringR + 8.0f }, pieces );
        pieces.clear();
        text.m_w += 2.0f * ringR + 16.0f;
        takeTop( text, 2.0f * ringR + 18.0f, 0.0f );
    }
    else
        pieces.push_back( title );
    pieces.push_back( textPiece( m_ui.text( key, args ), wide ? 23.0f : 26.0f, theme::Cream, FontE::TEXT, 0.0f,
                      0.0f ) );
    drawColumn( text, pieces );
    m_ui.preferFocus();
    if ( m_ui.pill( rectOf( action ), m_ui.text( "ui.start" ), PillE::PRIMARY, IconE::PLAYER_PLAY ) || autoNow )
    {
        m_autoAt    = m_now + 0.05;
        s.m_phase   = s.m_task.m_play ? PhaseE::PLAY : PhaseE::SHOW;
        s.m_shownAt = m_now;
        if ( !s.m_task.m_play && !turnableStep() && s.m_task.m_steps[ s.m_step ].m_kind != trainer::StepKindE::HAND )
            advance();
    }
    lessonHints( l, false, false );
}

void App::seatTag( Vector2 at, AlignE align, int seat, int party, bool gold )
{
    const bool        wide  = m_ui.layer() == CanvasE::LANDSCAPE;
    const float       size  = wide ? 19.0f : 22.0f, h = wide ? 36.0f : 42.0f, pad = 14.0f;
    const std::string name  = m_ui.text( "seat." + std::to_string( seat ) );
    const std::string side  = party >= 0 ? " · " + m_ui.text( "party." + std::to_string( party ) ) : "";
    const float       nameW = m_ui.width( name, size, FontE::SEMIBOLD );
    const float       w     = nameW + m_ui.width( side, size, FontE::MEDIUM ) + 2.0f * pad;
    float             x     = align == AlignE::LEFT ? at.x : align == AlignE::CENTRE ? at.x - w * 0.5f : at.x - w;
    x                       = std::clamp( x, 8.0f, m_ui.canvasWidth() - 8.0f - w );
    const Rectangle box     = { x, at.y, w, h };
    DrawRectangleRounded( box, 1.0f, 16, gold ? GoldGround : theme::GlassHigh );
    DrawRectangleRoundedLinesEx( box, 1.0f, 16, 1.0f, gold ? Fade( theme::Gold, 0.5f ) : theme::Line );
    const float y = at.y + ( h - size ) * 0.5f - 1.0f;
    m_ui.draw( name, x + pad, y, size, gold ? theme::TitleGold : theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
    if ( !side.empty() )
        m_ui.draw( side, x + pad + nameW, y, size, party == 0 ? theme::GoldText : theme::Kontra, AlignE::LEFT,
                   FontE::MEDIUM );
}

void App::stageTrick( RectT area, const std::vector<doko::Card> &cards, int leader, int count, int winner,
                      bool counted, const int *parties, int turn, bool you )
{
    const bool   wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const CrossT c    = crossLayout( area, wide ? 150.0f : 124.0f );
    for ( int i = 0; i < count && i < static_cast<int>( cards.size() ); ++i )
    {
        const int       seat = ( leader + i ) % doko::PlayerCount;
        const Rectangle box  = rectOf( c.m_card[ seat ] );
        const bool      won  = seat == winner;
        // The winning card glows: gold when the trick goes to the side counted, softly else.
        if ( won )
            m_ui.shadow( box, 10.0f, 20.0f, counted ? 0.8f : 0.45f, 0.0f, counted ? theme::Gold : theme::Cream );
        cardAt( m_ui, cards[ i ], box, c.m_angle[ seat ], WHITE, counted ? theme::Gold : theme::Soft,
                won ? 3.0f : 0.0f );
    }
    const trainer::TaskT &t = m_session.m_task;
    for ( int seat = 0; seat < doko::PlayerCount; ++seat )
    {
        if ( seat == 0 && !you )
            continue;
        const int  party = parties ? parties[ seat ] : -1;
        const bool gold  = seat == turn || ( parties && !m_session.m_game && t.m_countedSeats[ seat ] );
        seatTag( c.m_label[ seat ], c.m_align[ seat ], seat, party, gold );
    }
}

void App::stageChips( RectT &area, const std::vector<std::pair<std::string, ChipE>> &chips )
{
    if ( chips.empty() )
        return;
    const bool  wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const float h = wide ? 34.0f : 40.0f, gap = 10.0f;
    float       x = area.m_x, y = area.m_y;
    for ( const auto &[ text, kind ] : chips )
    {
        const float w = m_ui.chipWidth( text, IconE::NONE, h );
        if ( x > area.m_x && x + w > area.m_x + area.m_w )
        {
            x = area.m_x;
            y += h + 8.0f;
        }
        m_ui.chip( x, y, text, IconE::NONE, kind, AlignE::LEFT, h );
        x += w + gap;
    }
    takeTop( area, y + h - area.m_y, 12.0f );
}

int App::drawStage( const LessonLayoutT &l )
{
    SessionT             &s = m_session;
    const trainer::TaskT &t = s.m_task;
    if ( s.m_step >= static_cast<int>( t.m_steps.size() ) )
        return -1;
    const trainer::StepT &step   = t.m_steps[ s.m_step ];
    const bool            wide   = l.m_wide;
    const LookT           k      = lookOf( wide );
    RectT                 area   = l.m_stage;
    int                   result = -1;
    const bool            open   = s.m_phase == PhaseE::ASK || s.m_phase == PhaseE::FEEDBACK;
    const trainer::QuestionT *q  = open && s.m_question < static_cast<int>( t.m_questions.size() )
                                       ? &t.m_questions[ s.m_question ]
                                       : nullptr;
    const bool asking = s.m_phase == PhaseE::ASK;
    const bool cards  = q && isCardChoice( *q );
    const bool grid   = cards && q->m_kind == trainer::AnswerE::GRID;
    // The cards to choose lie on the stage (cards in a row or a situation's cards).
    const bool pick = cards && !grid && ( step.m_kind == trainer::StepKindE::CARDS ||
                                          step.m_kind == trainer::StepKindE::SITUATION );
    const int  given = !asking && !s.m_answers.empty() ? s.m_answers.back() : -1;

    // Chips over the stage: the trick shown, whether the parties are known, a solo, a notice.
    std::vector<std::pair<std::string, ChipE>> chips;
    const bool decision = t.m_type == trainer::TaskTypeE::DECISION;
    const bool parties  = s.m_revealed && t.m_type != trainer::TaskTypeE::RUNNING_SUM &&
                         t.m_type != trainer::TaskTypeE::CARD_TRACK && t.m_type != trainer::TaskTypeE::PARTY_SIGNS &&
                         t.m_type != trainer::TaskTypeE::PARTY_BETS && !decision &&
                         t.m_type != trainer::TaskTypeE::PLACEMENT;
    if ( step.m_kind == trainer::StepKindE::TRICK && !grid )
    {
        int tricks = 0, at = 0;
        for ( int i = 0; i < static_cast<int>( t.m_steps.size() ); ++i )
            if ( t.m_steps[ i ].m_kind == trainer::StepKindE::TRICK )
            {
                ++tricks;
                at = i <= s.m_step ? tricks : at;
            }
        if ( tricks > 1 )
            chips.push_back( { m_ui.text( "lesson.trick_of", { std::to_string( at ), std::to_string( tricks ) } ),
                               ChipE::NEUTRAL } );
        int re = 0;
        for ( const int p : t.m_parties )
            re += p == 0 ? 1 : 0;
        if ( ( parties || decision ) && re == 1 )
            for ( int seat = 0; seat < doko::PlayerCount; ++seat )
                if ( t.m_parties[ seat ] == 0 )
                    chips.push_back( { m_ui.text( "ui.solo", { m_ui.text( "seat." + std::to_string( seat ) ) } ),
                                       ChipE::GOLDEN } );
        if ( !parties && t.m_type == trainer::TaskTypeE::WATCH_GAME && !s.m_revealed )
            chips.push_back( { m_ui.text( "ui.parties_hidden" ), ChipE::NEUTRAL } );
    }
    if ( s.m_noticeAt >= 0.0 && m_now - s.m_noticeAt < 3.5 && !s.m_notice.empty() )
        chips.push_back( { s.m_notice, ChipE::GOLDEN } );
    stageChips( area, chips );

    // The aids at the foot: the table of values (A1), the order of the trumps (K1, B1).
    if ( t.m_showTable && t.m_lesson == "A1" )
    {
        // A chip per value ("A 11", "10 10" ...; the text separates them by three spaces), in a row in the middle.
        const float        h     = k.m_stageChip + 6.0f;
        const RectT        foot  = takeBottom( area, h, 12.0f );
        const std::string  table = m_ui.text( "ui.table" );
        std::vector<std::string> parts;
        for ( size_t at = 0; at <= table.size(); )
        {
            const size_t end = std::min( table.find( "   ", at ), table.size() );
            if ( end > at )
                parts.push_back( table.substr( at, end - at ) );
            at = end + 3;
        }
        float total = 0.0f;
        for ( const std::string &p : parts )
            total += m_ui.chipWidth( p, IconE::NONE, h ) + 10.0f;
        float x = foot.m_x + ( foot.m_w - total + 10.0f ) * 0.5f;
        for ( const std::string &p : parts )
            x += m_ui.chip( x, foot.m_y, p, IconE::NONE, ChipE::GOLDEN, AlignE::LEFT, h ) + 10.0f;
    }
    if ( t.m_showTable && ( t.m_lesson == "K1" || t.m_lesson == "B1" || t.m_lesson == "E1" ) )
    {
        const std::vector<doko::Card> order = doko::trumpOrder( doko::GameTypeE::NORMAL, t.m_rules );
        const float                   cw = std::min( wide ? 46.0f : 44.0f, area.m_w / order.size() - 6.0f );
        const RectT                   foot = takeBottom( area, cw * 1.6f + 30.0f, 12.0f );
        const float                   left = foot.m_x + ( foot.m_w - order.size() * ( cw + 6.0f ) + 6.0f ) * 0.5f;
        m_ui.heading( m_ui.text( "lesson.trumps" ), left, foot.m_y, wide ? 15.0f : 17.0f, theme::Mute );
        for ( size_t i = 0; i < order.size(); ++i )
            m_ui.drawCorner( order[ i ], { left + i * ( cw + 6.0f ), foot.m_y + 28.0f, cw, cw * 1.6f } );
    }

    // The cards in a row: those to choose, or the step's; while choosing they rise under the pointer and the
    // gamepad's focus, after the answer the right one has a mint rim and a wrong choice an amber one.
    auto row = [&]( const std::vector<doko::Card> &shown, RectT where, float widest )
    {
        const int  n      = static_cast<int>( shown.size() );
        const FanT fan    = rowLayout( n, where, widest, wide ? 28.0f : 16.0f );
        const bool mouse  = m_ui.input() == InputE::MOUSE;
        const float tilt[] = { -4.0f, -1.0f, 2.0f, 5.0f };
        for ( int i = 0; i < n; ++i )
        {
            Rectangle box   = rectOf( fan.m_cards[ i ] );
            Rectangle strip = box;
            if ( i + 1 < n && fan.m_step < fan.m_w )
                strip.width = fan.m_step;
            float angle = !pick && n <= 4 && n > 1 ? tilt[ i ] : 0.0f;
            Color rim   = theme::Gold;
            float width = 0.0f;
            if ( pick && asking )
            {
                if ( i == 0 )
                    m_ui.preferFocus(); // the gamepad and the arrows start on the first card to choose
                if ( m_ui.tapped( strip, TargetE::BUTTON ) )
                    result = i;
                // Under the mouse the card rises with a gold rim; the gamepad's focus draws its own ring round it.
                const bool lift = !m_ui.focused() && mouse && CheckCollisionPointRec( m_ui.pointer(), strip );
                if ( lift )
                {
                    box.y -= 14.0f;
                    width = 3.0f;
                }
            }
            else if ( pick && q )
            {
                // The puzzle keeps its solution to itself after a wrong card.
                const bool right = ( s.m_kind != KindE::PUZZLE || s.m_lastRight ) &&
                                   ( q->m_grade == trainer::GradeE::SET ? ( ( q->m_answer >> i ) & 1 ) != 0
                                                                        : q->m_answer == i );
                if ( right )
                {
                    rim   = theme::Mint;
                    width = 4.0f;
                }
                else if ( i == given )
                {
                    rim   = theme::Amber;
                    width = 4.0f;
                }
                angle = 0.0f;
            }
            cardAt( m_ui, shown[ i ], box, angle, WHITE, rim, width );
        }
        return fan;
    };
    auto choices = [&]()
    {
        std::vector<doko::Card> out;
        for ( const std::string &c : q->m_choices )
            out.push_back( *doko::parseCard( c ) );
        return out;
    };

    // The own hand at the foot (cards and partner lessons), without the cards already played.
    auto handAtFoot = [&]()
    {
        if ( t.m_hand.empty() )
            return;
        std::vector<doko::Card> left = t.m_hand;
        for ( int i = 0; i <= s.m_step; ++i )
        {
            const trainer::StepT &st = t.m_steps[ i ];
            if ( st.m_kind != trainer::StepKindE::TRICK )
                continue;
            for ( size_t c = 0; c < st.m_cards.size(); ++c )
                if ( ( st.m_leader + static_cast<int>( c ) ) % doko::PlayerCount == 0 )
                {
                    const auto it = std::find( left.begin(), left.end(), st.m_cards[ c ] );
                    if ( it != left.end() )
                        left.erase( it );
                }
        }
        const RectT      foot = takeBottom( area, wide ? 122.0f : 118.0f, 10.0f );
        const doko::Game sorter( t.m_rules, { left, {}, {}, {} }, 0 );
        const FanT       fan = fanLayout( static_cast<int>( left.size() ), foot, wide ? 72.0f : 68.0f,
                                          wide ? 62.0f : 58.0f, 4.0f, 6.0f );
        freeHand( left, fan, {}, {}, sorter, nullptr );
        const std::string label = m_ui.text( "ui.hand" );
        if ( !fan.m_cards.empty() &&
             fan.m_cards.front().m_x - 24.0f - area.m_x > m_ui.width( label, k.m_stageText - 2.0f, FontE::MEDIUM ) )
            m_ui.draw( label, fan.m_cards.front().m_x - 14.0f, foot.m_y + foot.m_h - k.m_stageText * 1.6f,
                       k.m_stageText - 2.0f, theme::Soft, AlignE::RIGHT, FontE::MEDIUM );
    };

    // Cards to mark (the big six, Füchse and Karlchen): they take the stage while the question is open, the own
    // hand stays at the foot.
    if ( grid )
    {
        handAtFoot();
        // A situation's table above the cards to mark (E2: the trick so far, the cards of the hand below it).
        if ( step.m_kind == trainer::StepKindE::SITUATION )
        {
            const float view = drawPlayView( step, area );
            if ( view > 0.0f )
                takeTop( area, view, 14.0f );
        }
        stageGrid( area, *q );
        return result;
    }

    switch ( step.m_kind )
    {
    case trainer::StepKindE::CARDS:
    {
        const std::vector<doko::Card> shown = pick ? choices() : step.m_cards;
        if ( shown.empty() )
        {
            // No cards (how many of a group the deck has): a small pile of backs.
            const float w = wide ? 150.0f : 160.0f;
            const Vector2 c = middleOf( area );
            for ( int i = 0; i < 5; ++i )
                m_ui.drawBack( { c.x - w * 0.5f - 44.0f + i * 22.0f, c.y - w * CardRatio * 0.5f - 12.0f + i * 6.0f, w,
                                 w * CardRatio } );
            break;
        }
        if ( t.m_type == trainer::TaskTypeE::WHO_TAKES )
        {
            const RectT foot = takeBottom( area, k.m_stageText * 1.3f, 8.0f );
            m_ui.draw( m_ui.text( "lesson.order" ), foot.m_x + foot.m_w * 0.5f, foot.m_y, k.m_stageText, theme::Soft,
                       AlignE::CENTRE );
        }
        const int   n      = static_cast<int>( shown.size() );
        const float widest = n == 1 ? ( wide ? 210.0f : 230.0f ) : n == 2 ? ( wide ? 190.0f : 210.0f )
                                                                          : ( wide ? 166.0f : 150.0f );
        const FanT fan = row( shown, area, widest );
        // The placement's running part: the cards are a trick to tap once counted.
        if ( t.m_type == trainer::TaskTypeE::PLACEMENT && step.m_counted && s.m_phase == PhaseE::SHOW &&
             !fan.m_cards.empty() )
        {
            const RectT a = fan.m_cards.front(), b = fan.m_cards.back();
            if ( m_ui.tapped( { a.m_x, a.m_y, b.m_x + b.m_w - a.m_x, a.m_h }, TargetE::NONE ) )
                result = doko::PlayerCount;
        }
        break;
    }
    case trainer::StepKindE::TRICK:
    {
        // A11: the talk above the trick; its strip stays free when nobody speaks, so the cards do not jump.
        if ( !t.m_talk.empty() )
            drawTalk( takeTop( area, wide ? 92.0f : 104.0f, 6.0f ) );
        handAtFoot();
        // The pile of turned tricks (running totals), at the right of the foot.
        if ( s.m_pile > 0 && t.m_type == trainer::TaskTypeE::RUNNING_SUM )
        {
            const float w = wide ? 66.0f : 62.0f;
            const float x = area.m_x + area.m_w - w - 18.0f, y = area.m_y + area.m_h - w * CardRatio - 34.0f;
            for ( int i = 0; i < std::min( s.m_pile, 6 ); ++i )
                m_ui.drawBack( { x + i * 2.0f, y - i * 3.0f, w, w * CardRatio } );
            m_ui.draw( m_ui.text( "lesson.pile", { std::to_string( s.m_pile ) } ), x + w * 0.5f,
                       y + w * CardRatio + 6.0f, wide ? 17.0f : 20.0f, theme::Soft, AlignE::CENTRE, FontE::MEDIUM );
        }
        std::array<int, doko::PlayerCount> shownParties = t.m_parties;
        stageTrick( area, step.m_cards, step.m_leader, 4, step.m_winner, step.m_showSide && step.m_counted,
                    parties || decision ? shownParties.data() : nullptr, -1, true );
        if ( s.m_phase == PhaseE::SHOW && m_ui.tapped( rectOf( area ), TargetE::NONE ) )
            result = doko::PlayerCount;
        break;
    }
    case trainer::StepKindE::HAND:
    {
        // The hand as a fan, sorted as in a normal game; below it its line or, K9, what has run of the suit.
        std::vector<std::string> args;
        for ( const std::string &a : step.m_args )
            args.push_back( argText( a ) );
        const bool        run  = t.m_type == trainer::TaskTypeE::SUIT_RUN;
        const std::string line = run || step.m_text.empty() ? std::string() : m_ui.text( step.m_text, args );
        const float       textH = run ? ( wide ? 170.0f : 190.0f )
                                      : line.empty() ? 0.0f
                                                     : m_ui.measureWrapped( line, area.m_w - 40.0f, k.m_stageText );
        const float handH = std::min( area.m_h - textH - ( textH > 0.0f ? 18.0f : 0.0f ),
                                      ( wide ? 150.0f : 120.0f ) * CardRatio + 40.0f );
        // The hand and its line together in the middle of the stage (a little above it).
        const float spare = std::max( 0.0f, area.m_h - handH - textH - ( textH > 0.0f ? 18.0f : 0.0f ) );
        takeTop( area, spare * 0.4f, 0.0f );
        const RectT hand  = takeTop( area, std::max( 60.0f, handH ), 18.0f );
        const doko::Game sorter( t.m_rules, { step.m_cards, {}, {}, {} }, 0 );
        const FanT fan = fanLayout( static_cast<int>( step.m_cards.size() ), hand, wide ? 150.0f : 120.0f,
                                    wide ? 124.0f : 100.0f, 5.0f, 10.0f );
        freeHand( step.m_cards, fan, {}, {}, sorter, nullptr );
        if ( run )
            drawRunFacts( step, area );
        else if ( !line.empty() )
            m_ui.drawWrapped( line, area.m_x + area.m_w * 0.5f, area.m_y, area.m_w - 40.0f, k.m_stageText,
                              theme::GoldText, AlignE::CENTRE );
        break;
    }
    case trainer::StepKindE::SITUATION:
    {
        std::vector<std::string> args;
        for ( const std::string &a : step.m_args )
            args.push_back( argText( a ) );
        const float view = drawPlayView( step, area );
        if ( view > 0.0f )
            takeTop( area, view, 14.0f );
        const std::vector<doko::Card> shown = pick ? choices() : step.m_cards;
        const std::string             text  = m_ui.text( step.m_text, args );
        if ( shown.empty() )
        {
            // Words only: in the middle of the stage, a little larger; the hand shown before stays above them.
            const trainer::StepT *hand = nullptr;
            for ( int i = 0; i < s.m_step; ++i )
                hand = t.m_steps[ i ].m_kind == trainer::StepKindE::HAND ? &t.m_steps[ i ] : hand;
            if ( hand && !hand->m_cards.empty() )
            {
                const RectT      top = takeTop( area, std::min( area.m_h * 0.55f,
                                                ( wide ? 140.0f : 112.0f ) * CardRatio + 40.0f ),
                                                24.0f );
                const doko::Game sorter( t.m_rules, { hand->m_cards, {}, {}, {} }, 0 );
                const FanT       fan = fanLayout( static_cast<int>( hand->m_cards.size() ), top, wide ? 140.0f : 112.0f,
                                                  wide ? 118.0f : 96.0f, 5.0f, 10.0f );
                freeHand( hand->m_cards, fan, {}, {}, sorter, nullptr );
            }
            const float size = k.m_stageText + 4.0f;
            const float h    = m_ui.measureWrapped( text, area.m_w - 60.0f, size );
            m_ui.drawWrapped( text, area.m_x + area.m_w * 0.5f, area.m_y + std::max( 0.0f, ( area.m_h - h ) * 0.4f ),
                              area.m_w - 60.0f, size, theme::Cream, AlignE::CENTRE );
            break;
        }
        // With cards: the cards take the stage, the words stand in the panel (situationText()).
        row( shown, area, wide ? 170.0f : 150.0f );
        break;
    }
    }
    return result;
}

void App::stageGrid( RectT area, const trainer::QuestionT &q )
{
    SessionT                &s      = m_session;
    const bool               wide   = m_ui.layer() == CanvasE::LANDSCAPE;
    const bool               asking = s.m_phase == PhaseE::ASK;
    const int                given  = !asking && !s.m_answers.empty() ? s.m_answers.back() : 0;
    const int                n      = static_cast<int>( q.m_choices.size() );
    const int                perRow = n <= ( wide ? 6 : 4 ) ? n : ( n + 1 ) / 2;
    const std::vector<RectT> boxes  = gridLayout( n, area, wide ? 130.0f : 132.0f, perRow, 18.0f );
    const int                mask   = asking ? s.m_mask : given;
    for ( int i = 0; i < n; ++i )
    {
        const doko::Card card = *doko::parseCard( q.m_choices[ i ] );
        Rectangle        box  = rectOf( boxes[ i ] );
        const bool       on   = ( mask >> i ) & 1;
        Color            rim  = theme::Gold;
        float            w    = on ? 3.0f : 0.0f;
        if ( asking )
        {
            if ( i == 0 )
                m_ui.preferFocus();
            if ( m_ui.tapped( box, TargetE::BUTTON ) || typedChoice( n ) == i )
                s.m_mask ^= 1 << i;
        }
        else
        {
            // After the answer: the cards that are out in mint, a wrong mark (or a missed card) in amber.
            const bool right = ( q.m_answer >> i ) & 1;
            rim              = right ? theme::Mint : theme::Amber;
            w                = right || on ? 4.0f : 0.0f;
        }
        const bool lit = asking ? on : on || ( ( q.m_answer >> i ) & 1 );
        cardAt( m_ui, card, box, 0.0f, lit ? WHITE : asking ? Color{ 196, 196, 196, 255 } : Dimmed, rim, w );
        if ( on && asking )
        {
            const Vector2 c = { box.x + box.width - 6.0f, box.y + 6.0f };
            DrawCircleV( c, 15.0f, theme::Gold );
            m_ui.icon( IconE::CHECK, c, 20.0f, theme::GoldInk );
        }
    }
}

void App::drawRunFacts( const trainer::StepT &step, RectT area )
{
    // m_args: the suit's text key, the codes of its cards played, the voids ("seat:group ..."), the tricks played.
    if ( step.m_args.size() < 4 )
        return;
    const bool        wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const float       size = wide ? 20.0f : 24.0f;
    const float       x    = area.m_x + 20.0f, w = area.m_w - 40.0f;
    const std::string suit = argText( step.m_args[ 0 ] );
    if ( step.m_text == "run.fresh" )
    {
        m_ui.drawWrapped( m_ui.text( "run.fresh", { suit } ), area.m_x + area.m_w * 0.5f, area.m_y, w, size,
                          theme::GoldText, AlignE::CENTRE );
        return;
    }
    const std::vector<doko::Card> run = doko::parseCards( step.m_args[ 1 ] );
    float                         y   = area.m_y;
    const std::string facts = m_ui.text( "run.facts", { step.m_args[ 3 ], suit } ) +
                              ( run.empty() ? " " + m_ui.text( "run.none" ) : "" );
    m_ui.draw( facts, x, y, m_ui.fitted( facts, size, w, FontE::SEMIBOLD ), theme::GoldText, AlignE::LEFT,
               FontE::SEMIBOLD );
    y += size * 1.5f;
    const float cw = wide ? 44.0f : 46.0f;
    for ( size_t i = 0; i < run.size(); ++i )
        m_ui.drawCorner( run[ i ], { x + i * ( cw + 6.0f ), y, cw, cw * 1.6f } );
    if ( !run.empty() )
        y += cw * 1.6f + 12.0f;
    std::string voids;
    for ( size_t at = 0; at < step.m_args[ 2 ].size(); at += 4 )
    {
        // "s:g" pairs, separated by spaces.
        const std::string seat  = "seat." + step.m_args[ 2 ].substr( at, 1 );
        const std::string group = "suit." + step.m_args[ 2 ].substr( at + 2, 1 );
        voids += ( voids.empty() ? "" : " · " ) + m_ui.text( "run.void", { m_ui.text( seat ), m_ui.text( group ) } );
    }
    m_ui.drawWrapped( voids.empty() ? m_ui.text( "run.no_void" ) : voids, x, y, w, size, theme::Cream );
}

float App::pieceHeight( const PieceT &piece, float width, float size ) const
{
    switch ( piece.m_kind )
    {
    case PieceT::KindE::CHIPS:
    {
        // As many rows as the chips need.
        int   lines = 1;
        float x     = 0.0f;
        for ( size_t at = 0; at <= piece.m_text.size(); )
        {
            const size_t      end = std::min( piece.m_text.find( '\n', at ), piece.m_text.size() );
            const float       w   = m_ui.chipWidth( piece.m_text.substr( at, end - at ), piece.m_icon, size );
            if ( x > 0.0f && x + w > width )
            {
                ++lines;
                x = 0.0f;
            }
            x += w + 10.0f;
            at = end + 1;
        }
        return lines * ( size + 8.0f ) - 8.0f + piece.m_gap;
    }
    case PieceT::KindE::TERMS:
        return termChipsHeight( piece.m_terms, width, size ) + piece.m_gap;
    case PieceT::KindE::HEADING:
    case PieceT::KindE::CHIP:
    case PieceT::KindE::BARS: return size + piece.m_gap;
    default:
        return ( piece.m_text.empty() ? 0.0f : m_ui.measureWrapped( piece.m_text, width, size, piece.m_font ) ) +
               piece.m_gap;
    }
}

float App::drawColumn( RectT area, std::vector<PieceT> pieces )
{
    SessionT &s = m_session;
    auto total = [&]()
    {
        float h = 0.0f;
        for ( const PieceT &p : pieces )
            h += pieceHeight( p, area.m_w, p.m_size );
        return h;
    };
    // Too high: the pieces that may shrink do, a step at a time; what then still does not fit scrolls.
    float h = total();
    while ( h > area.m_h )
    {
        bool shrunk = false;
        for ( PieceT &p : pieces )
            if ( p.m_min > 0.0f && p.m_size > p.m_min )
            {
                p.m_size = std::max( p.m_min, p.m_size - 1.0f );
                shrunk   = true;
            }
        if ( !shrunk )
            break;
        h = total();
    }
    const bool scrolls = h > area.m_h + 0.5f;
    float      y       = area.m_y;
    if ( scrolls )
    {
        m_ui.beginScroll( rectOf( area ), h, s.m_scroll );
        y += s.m_scroll;
    }
    else
        s.m_scroll = 0.0f;
    for ( const PieceT &p : pieces )
    {
        switch ( p.m_kind )
        {
        case PieceT::KindE::HEADING: m_ui.heading( p.m_text, area.m_x, y, p.m_size, p.m_colour ); break;
        case PieceT::KindE::CHIP:
            m_ui.chip( area.m_x, y, p.m_text, p.m_icon, p.m_chip, AlignE::LEFT, p.m_size );
            break;
        case PieceT::KindE::CHIPS:
        {
            float x = area.m_x, at = y;
            for ( size_t from = 0; from <= p.m_text.size(); )
            {
                const size_t      end  = std::min( p.m_text.find( '\n', from ), p.m_text.size() );
                const std::string text = p.m_text.substr( from, end - from );
                const float       w    = m_ui.chipWidth( text, p.m_icon, p.m_size );
                if ( x > area.m_x && x + w > area.m_x + area.m_w )
                {
                    x = area.m_x;
                    at += p.m_size + 8.0f;
                }
                x += m_ui.chip( x, at, text, p.m_icon, p.m_chip, AlignE::LEFT, p.m_size ) + 10.0f;
                from = end + 1;
            }
            break;
        }
        case PieceT::KindE::TERMS: termChips( p.m_terms, area.m_x, y, area.m_w, p.m_size ); break;
        case PieceT::KindE::BARS:
        {
            // The rollout's outcomes as bars, growing; the number of tricks under each.
            int most = 1;
            for ( const int n : p.m_values )
                most = std::max( most, n );
            const float grow = static_cast<float>( std::min( 1.0, ( m_now - s.m_shownAt ) / 1.2 ) );
            const float w    = area.m_w / std::max<size_t>( 1, p.m_values.size() );
            const float foot = y + p.m_size - 20.0f;
            for ( size_t i = 0; i < p.m_values.size(); ++i )
            {
                const float bar = ( p.m_size - 26.0f ) * grow * p.m_values[ i ] / most;
                if ( bar > 0.5f )
                    DrawRectangleRounded( { area.m_x + i * w + 2.0f, foot - bar, w - 4.0f, bar }, 0.3f, 6,
                                          theme::Gold );
                m_ui.draw( std::to_string( i ), area.m_x + i * w + w * 0.5f, foot + 3.0f, 16.0f, theme::Soft,
                           AlignE::CENTRE );
            }
            break;
        }
        default:
            if ( !p.m_text.empty() )
                m_ui.drawWrapped( p.m_text, area.m_x, y, area.m_w, p.m_size, p.m_colour, AlignE::LEFT, p.m_font );
            break;
        }
        y += pieceHeight( p, area.m_w, p.m_size );
    }
    if ( scrolls )
        m_ui.endScroll( s.m_scroll );
    return std::min( h, area.m_h );
}

std::string App::situationText() const
{
    const SessionT       &s = m_session;
    const trainer::TaskT &t = s.m_task;
    if ( s.m_step >= static_cast<int>( t.m_steps.size() ) )
        return {};
    const trainer::StepT &step = t.m_steps[ s.m_step ];
    if ( step.m_kind != trainer::StepKindE::SITUATION || step.m_cards.empty() )
        return {};
    std::vector<std::string> args;
    for ( const std::string &a : step.m_args )
        args.push_back( argText( a ) );
    return m_ui.text( step.m_text, args );
}

const trainer::TalkT *App::talkNow() const
{
    const SessionT &s = m_session;
    for ( const trainer::TalkT &talk : s.m_task.m_talk )
        if ( talk.m_step == s.m_step )
            return &talk;
    return nullptr;
}

bool App::talkPending() const
{
    const trainer::TalkT *talk = talkNow();
    return m_session.m_phase == PhaseE::SHOW && talk && talk->m_asks && m_session.m_talkReply != m_session.m_step;
}

void App::drawTalk( RectT strip )
{
    SessionT             &s    = m_session;
    const trainer::TalkT *talk = talkNow();
    if ( !talk || s.m_phase != PhaseE::SHOW )
        return;
    const std::string who = doko::character( talk->m_who ).m_id;
    if ( s.m_talkSaid != s.m_step )
    {
        s.m_talkSaid = s.m_step;
        if ( !m_ui.audio().voice( who, talk->m_line ) )
            m_ui.soundSay();
    }
    // The speaker's medallion on his side of the table, the words beside it in a paper bubble.
    const bool        wide  = m_ui.layer() == CanvasE::LANDSCAPE;
    const float       r     = strip.m_h * 0.36f;
    const float       size  = wide ? 21.0f : 24.0f;
    const std::string words = m_ui.text( "talk." + who + "." + talk->m_line );
    const std::string name  = m_ui.text( "char." + who );
    const float       room  = strip.m_w - 2.0f * r - 60.0f;
    const float       textW = std::min( room, m_ui.width( words, size, FontE::MEDIUM ) );
    const float       textH = m_ui.measureWrapped( words, textW + 2.0f, size, FontE::MEDIUM );
    const float       boxW  = textW + 34.0f;
    const float       boxH  = std::min( strip.m_h, textH + 22.0f );
    const float       all   = 2.0f * r + 14.0f + boxW;
    const float       free  = strip.m_w - all;
    const float       left  = strip.m_x + ( talk->m_seat == 1 ? 0.0f : talk->m_seat == 2 ? free * 0.5f : free );
    const bool        right = talk->m_seat == 3; // the speaker sits at the right end, his bubble left of him
    const float       mx    = right ? left + all - r : left + r;
    const float       cy    = strip.m_y + r + 2.0f;
    drawCharacterMedal( { mx, cy }, talk->m_who, r );
    m_ui.draw( name, mx, cy + r + 2.0f, wide ? 16.0f : 18.0f, theme::Soft, AlignE::CENTRE, FontE::MEDIUM );
    const Rectangle box = { right ? left : left + 2.0f * r + 14.0f, cy - boxH * 0.5f, boxW, boxH };
    m_ui.shadow( box, 16.0f );
    DrawRectangleRounded( box, 0.42f, 10, theme::Paper );
    DrawRectangleRoundedLinesEx( box, 0.42f, 10, 2.0f, theme::Gold );
    m_ui.drawWrapped( words, box.x + boxW * 0.5f, box.y + ( boxH - textH ) * 0.5f, textW + 2.0f, size, theme::Ink,
                      AlignE::CENTRE, FontE::MEDIUM );
}

std::string App::watchText() const
{
    const SessionT       &s = m_session;
    const trainer::TaskT &t = s.m_task;
    if ( !t.m_talk.empty() )
        return m_ui.text( "lesson.watch.loud", { m_ui.text( "party." + std::to_string( t.m_counted ) ) } );
    bool story = false, both = false;
    for ( size_t i = 0; i < t.m_questions.size(); ++i )
    {
        story = story || t.m_questions[ i ].m_prompt == "q.who_took";
        both  = both || ( i > 0 && t.m_questions[ i ].m_prompt == "q.watch" &&
                         t.m_questions[ i - 1 ].m_prompt == "q.watch" );
    }
    if ( story )
        return m_ui.text( "lesson.watch.story" );
    switch ( t.m_type )
    {
    case trainer::TaskTypeE::BASICS: return m_ui.text( "lesson.watch.queens" ); // E4: the tricks before the partner
    case trainer::TaskTypeE::RUNNING_SUM: return m_ui.text( "lesson.watch.count" );
    case trainer::TaskTypeE::SIDE_SUM: return m_ui.text( "lesson.watch.side" );
    case trainer::TaskTypeE::WATCH_GAME:
    case trainer::TaskTypeE::DECISION:
        if ( both )
            return m_ui.text( "lesson.watch.both" );
        if ( !s.m_revealed )
            return m_ui.text( "lesson.watch.open" );
        return m_ui.text( "lesson.watch.party", { m_ui.text( "party." + std::to_string( t.m_counted ) ) } );
    case trainer::TaskTypeE::CARD_TRACK: return m_ui.text( "lesson.watch.cards" );
    case trainer::TaskTypeE::PARTY_SIGNS: return m_ui.text( "lesson.watch.signs" );
    case trainer::TaskTypeE::PARTY_BETS: return m_ui.text( "lesson.watch.bets" );
    case trainer::TaskTypeE::PLACEMENT:
        return m_ui.text( t.m_steps[ s.m_step ].m_kind == trainer::StepKindE::TRICK ? "ui.placement_count"
                                                                                     : "lesson.watch.count" );
    default: return m_ui.text( s.m_kind == KindE::PUZZLE ? "puzzle.watch" : "lesson.watch.any" );
    }
}

bool App::panelShow( RectT panel, bool turn )
{
    const SessionT       &s    = m_session;
    const trainer::TaskT &t    = s.m_task;
    const trainer::StepT &step = t.m_steps[ s.m_step ];
    const bool            wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const LookT           k    = lookOf( wide );
    RectT                 in   = inset( panel, k.m_pad, k.m_pad );
    const RectT           foot = takeBottom( in, k.m_pill, 16.0f );
    const float           wh   = widgetHeight( in.m_w );
    if ( wh > 0.0f )
        drawWidget( takeBottom( in, wh, 18.0f ) );
    std::vector<PieceT> pieces;
    // A11: somebody asks something; two replies, both fine, then the trick can be turned.
    if ( talkPending() )
    {
        const trainer::TalkT &talk = *talkNow();
        const std::string     who  = doko::character( talk.m_who ).m_id;
        const std::string     key  = "talk." + who + "." + talk.m_line;
        std::string name = m_ui.text( "char." + who ); // plain letters, in capitals like every heading
        for ( char &c : name )
            c = static_cast<char>( std::toupper( static_cast<unsigned char>( c ) ) );
        pieces.push_back( headingPiece( m_ui.text( "lesson.talk.asks", { name } ), k.m_heading ) );
        pieces.push_back( textPiece( m_ui.text( key ), k.m_question, theme::TitleGold, FontE::TITLE, k.m_questionMin,
                                     16.0f ) );
        pieces.push_back( textPiece( m_ui.text( "lesson.talk.reply" ), k.m_body, theme::Soft, FontE::TEXT,
                                     k.m_small ) );
        const RectT first = takeBottom( in, k.m_pill, 12.0f );
        drawColumn( in, pieces );
        int typed = typedChoice( 2 );
        m_ui.preferFocus();
        if ( m_ui.pill( rectOf( first ), m_ui.text( key + ".a" ), PillE::SECONDARY ) )
            typed = 0;
        if ( m_ui.pill( rectOf( foot ), m_ui.text( key + ".b" ), PillE::SECONDARY ) )
            typed = 1;
        if ( typed >= 0 )
        {
            m_session.m_talkReply = m_session.m_step;
            m_session.m_shownAt   = m_now; // a trick that runs by itself gets its full time again
        }
        return false;
    }
    // The Einstieg's tricks (E4) and the puzzle's are only looked at, not counted.
    const bool look = t.m_type == trainer::TaskTypeE::BASICS || s.m_kind == KindE::PUZZLE;
    if ( turn )
    {
        pieces.push_back( headingPiece( m_ui.text( look ? "lesson.heading.look" : "lesson.heading.watch" ),
                                        k.m_heading ) );
        pieces.push_back( textPiece( watchText(), k.m_body + 2.0f, theme::Cream, FontE::MEDIUM, k.m_body - 2.0f,
                          14.0f ) );
        pieces.push_back( textPiece( m_ui.text( look ? "lesson.tap_next"
                                                     : t.m_tempoMs > 0 ? "lesson.runs" : "lesson.tap_flip" ),
                                     k.m_small, theme::Soft, FontE::TEXT, k.m_small - 2.0f, 18.0f ) );
        if ( !t.m_talk.empty() && s.m_step == 0 )
            pieces.push_back( textPiece( m_ui.text( "lesson.watch.loud_tip" ), k.m_small, theme::Soft, FontE::TEXT,
                                         k.m_small - 2.0f, 18.0f ) );
        // Whose tricks count, once that is known: the seats as gold chips.
        const bool known = s.m_revealed && ( t.m_type == trainer::TaskTypeE::SIDE_SUM ||
                                             t.m_type == trainer::TaskTypeE::WATCH_GAME );
        bool both = false;
        for ( size_t i = 1; i < t.m_questions.size(); ++i )
            both = both || ( t.m_questions[ i ].m_prompt == "q.watch" && t.m_questions[ i - 1 ].m_prompt == "q.watch" );
        if ( known && !both )
        {
            pieces.push_back( headingPiece( m_ui.text( "lesson.heading.counted" ), k.m_heading, theme::Mute ) );
            PieceT seats = chipPiece( "", k.m_chip * 0.85f, ChipE::GOLDEN );
            seats.m_kind = PieceT::KindE::CHIPS;
            for ( int seat = 0; seat < doko::PlayerCount; ++seat )
                if ( t.m_countedSeats[ seat ] )
                {
                    const std::string name = m_ui.text( "seat." + std::to_string( seat ) );
                    seats.m_text += ( seats.m_text.empty() ? "" : "\n" ) + name;
                }
            pieces.push_back( seats );
        }
    }
    else
    {
        const bool hand = step.m_kind == trainer::StepKindE::HAND;
        pieces.push_back( headingPiece( m_ui.text( hand ? "lesson.heading.hand" : "lesson.heading.look" ),
                                        k.m_heading ) );
        const std::string words = situationText();
        if ( !words.empty() )
            pieces.push_back( textPiece( words, k.m_body + 2.0f, theme::Cream, FontE::MEDIUM, k.m_small ) );
        pieces.push_back( textPiece( m_ui.text( hand ? "lesson.look.hand" : "lesson.look.situation" ),
                                     words.empty() ? k.m_body + 2.0f : k.m_small,
                                     words.empty() ? theme::Cream : theme::Soft, FontE::MEDIUM, k.m_small - 2.0f ) );
    }
    drawColumn( in, pieces );
    const std::string label = !turn ? m_ui.text( "ui.continue" )
                                    : m_ui.text( t.m_tempoMs > 0 || look ? "lesson.next_trick" : "lesson.flip" );
    m_ui.preferFocus();
    return m_ui.pill( rectOf( foot ), label, PillE::PRIMARY, turn ? IconE::REFRESH : IconE::PLAYER_PLAY );
}

void App::panelAsk( RectT panel, int chosen )
{
    SessionT                 &s    = m_session;
    const trainer::TaskT     &t    = s.m_task;
    const trainer::QuestionT &q    = t.m_questions[ s.m_question ];
    const bool                wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const LookT               k    = lookOf( wide );
    RectT                     in   = inset( panel, k.m_pad, k.m_pad );
    const int                 n    = static_cast<int>( t.m_questions.size() );

    // The question: the placement's card values count only when quick (trainer::PlacementSeconds), so it says so.
    const bool  quick = t.m_type == trainer::TaskTypeE::PLACEMENT && q.m_prompt == "q.card_value";
    std::vector<PieceT> pieces;
    pieces.push_back( headingPiece( n > 1 ? m_ui.text( "lesson.heading.ask_of", { std::to_string( s.m_question + 1 ),
                                                                                 std::to_string( n ) } )
                                          : m_ui.text( "lesson.heading.ask" ),
                                    k.m_heading ) );
    pieces.push_back( textPiece( quick ? m_ui.text( "q.card_value_fast" ) : promptText( q ), k.m_question,
                                 theme::TitleGold, FontE::TITLE, k.m_questionMin, 16.0f ) );
    // The situation's words (Spielführung, „Meine Fehler“): under the question, the cards are on the stage.
    const std::string words = situationText();
    if ( !words.empty() )
        pieces.push_back( textPiece( words, k.m_body, theme::Cream, FontE::TEXT, k.m_small, 14.0f ) );
    const bool cards = isCardChoice( q );
    const bool grid  = q.m_kind == trainer::AnswerE::GRID;
    const trainer::StepKindE kind = t.m_steps[ std::min( s.m_step, static_cast<int>( t.m_steps.size() ) - 1 ) ].m_kind;
    const bool onStage = cards && ( grid || ( !s.m_game && ( kind == trainer::StepKindE::CARDS ||
                                                            kind == trainer::StepKindE::SITUATION ) ) );
    float textMin = 0.0f;
    for ( const PieceT &p : pieces )
        textMin += pieceHeight( p, in.m_w, p.m_min > 0.0f ? p.m_min : p.m_size );

    if ( q.m_kind == trainer::AnswerE::NUMBER )
    {
        // The number field, the round keys (1 2 3 rubber / 4 5 6 0 / 7 8 9 OK), the main action „Prüfen“; the keys
        // shrink a little when the question needs the room.
        float d = k.m_key;
        auto  need = [&]( float key ) { return k.m_field + 14.0f + keypadHeight( key ) + 18.0f + k.m_pill; };
        while ( d > k.m_keyMin && need( d ) + textMin + 12.0f > in.m_h )
            d -= 2.0f;
        RectT foot = takeBottom( in, need( d ), 12.0f );
        drawColumn( in, pieces );
        const Rectangle field = { foot.m_x, foot.m_y, foot.m_w, k.m_field };
        DrawRectangleRounded( field, 0.36f, 12, Fade( theme::FeltDark, 0.55f ) );
        DrawRectangleRoundedLinesEx( field, 0.36f, 12, 1.0f, theme::Line );
        const float digits = wide ? 38.0f : 46.0f;
        const float tw     = m_ui.width( s.m_entry, digits, FontE::MEDIUM );
        m_ui.draw( s.m_entry, field.x + field.width * 0.5f, field.y + ( field.height - digits ) * 0.5f - 2.0f, digits,
                   theme::Cream, AlignE::CENTRE, FontE::MEDIUM );
        if ( std::fmod( m_now, 1.0 ) < 0.6 )
            DrawRectangleRec( { field.x + field.width * 0.5f + tw * 0.5f + 4.0f, field.y + field.height * 0.22f, 3.0f,
                                field.height * 0.56f },
                              theme::Gold );
        const KeypadT pad = keypadLayout( { foot.m_x, foot.m_y + k.m_field + 14.0f, foot.m_w, keypadHeight( d ) }, d );
        static const char *const digitsOf[ 12 ] = { "1", "2", "3", "", "4", "5", "6", "0", "7", "8", "9", "" };
        bool done = false;
        for ( int i = 0; i < 12; ++i )
        {
            if ( i == 3 )
            {
                if ( m_ui.numberKey( pad.m_key[ i ], "", IconE::BACKSPACE, false, pad.m_d, !s.m_entry.empty() ) )
                    s.m_entry.pop_back();
            }
            else if ( i == 11 )
                done = m_ui.numberKey( pad.m_key[ i ], "", IconE::CHECK, true, pad.m_d, !s.m_entry.empty() ) || done;
            else
            {
                if ( i == 0 )
                    m_ui.preferFocus();
                if ( m_ui.numberKey( pad.m_key[ i ], digitsOf[ i ], IconE::NONE, false,
                     pad.m_d ) && s.m_entry.size() < 3 )
                    s.m_entry += digitsOf[ i ];
            }
        }
        const RectT check = { foot.m_x, foot.m_y + foot.m_h - k.m_pill, foot.m_w, k.m_pill };
        done = m_ui.pill( rectOf( check ), m_ui.text( "lesson.check" ), PillE::PRIMARY, IconE::CHECK,
                          !s.m_entry.empty() ) ||
               done;
        // The keyboard: digits, the rubber (and X on the gamepad); Enter taps „Prüfen“, the main action.
        for ( const char c : m_ui.typed() )
            if ( c >= '0' && c <= '9' && s.m_entry.size() < 3 )
                s.m_entry += c;
        if ( ( m_ui.key( KEY_BACKSPACE ) || m_ui.padPressed( PadE::X ) ) && !s.m_entry.empty() )
            s.m_entry.pop_back();
        if ( done && !s.m_entry.empty() )
            answer( std::stoi( s.m_entry ) );
        return;
    }

    if ( onStage )
    {
        // The cards to choose or to mark lie on the stage.
        pieces.push_back( textPiece( m_ui.text( grid ? "lesson.tap_cards" : "lesson.tap_card" ), k.m_body,
                                     theme::Soft, FontE::TEXT, k.m_small ) );
        if ( !grid )
        {
            drawColumn( in, pieces );
            // The keys 1 to n choose the cards on the stage from the left.
            const int typed = typedChoice( static_cast<int>( q.m_choices.size() ) );
            chosen          = typed >= 0 ? typed : chosen;
            if ( chosen >= 0 && chosen < static_cast<int>( q.m_choices.size() ) )
                answer( chosen );
            return;
        }
        pieces.push_back( chipPiece( m_ui.text( "lesson.marked", { std::to_string( trainer::bitCount( s.m_mask ) ) } ),
                                     k.m_chip * 0.85f, s.m_mask ? ChipE::GOLDEN : ChipE::NEUTRAL, IconE::CHECK ) );
        const RectT foot = takeBottom( in, k.m_pill, 12.0f );
        drawColumn( in, pieces );
        if ( m_ui.pill( rectOf( foot ), m_ui.text( "lesson.check" ), PillE::PRIMARY, IconE::CHECK ) )
            answer( s.m_mask );
        return;
    }

    // The choices as tiles: one column, two from six choices on; seats to mark toggle and are checked with „Prüfen“.
    const int choices = static_cast<int>( q.m_choices.size() );
    const int cols    = choices > 5 ? 2 : 1;
    const int lines   = ( choices + cols - 1 ) / cols;
    const float gap   = wide ? 10.0f : 12.0f;
    const float pillH = grid ? k.m_pill + 14.0f : 0.0f;
    float tileH = k.m_tile;
    while ( tileH > k.m_tileMin && lines * ( tileH + gap ) - gap + pillH + textMin + 16.0f > in.m_h )
        tileH -= 2.0f;
    RectT foot = takeBottom( in, lines * ( tileH + gap ) - gap + pillH, 16.0f );
    drawColumn( in, pieces );
    const float tileW = ( foot.m_w - ( cols - 1 ) * gap ) / cols;
    // The keys 1 to n choose the tiles (or switch them, for seats to mark).
    const int typed = typedChoice( choices );
    for ( int i = 0; i < choices; ++i )
    {
        const Rectangle box = { foot.m_x + ( i % cols ) * ( tileW + gap ), foot.m_y + ( i / cols ) * ( tileH + gap ),
                                tileW, tileH };
        const bool on = grid && ( ( s.m_mask >> i ) & 1 );
        std::string label;
        if ( const std::optional<doko::Card> c = doko::parseCard( q.m_choices[ i ] ) )
            label = cardName( *c );
        else
            label = m_ui.text( q.m_choices[ i ] );
        if ( i == 0 )
            m_ui.preferFocus();
        const bool hit  = m_ui.card( box, 16.0f, on ? GlassE::GOLDEN : GlassE::HIGH ) || typed == i;
        // The label: as large as the setting asks, smaller or in two lines when long.
        const float room = box.width - ( on ? 52.0f : 28.0f );
        const float want = k.m_tileText * m_ui.textScale();
        const float size = m_ui.fitted( label, want, room, FontE::SEMIBOLD );
        const Color ink  = on ? theme::TitleGold : theme::Cream;
        if ( size >= want * 0.8f || size >= 18.0f )
            m_ui.draw( label, box.x + box.width * 0.5f - ( on ? 12.0f : 0.0f ),
                       box.y + ( box.height - size ) * 0.5f - 1.0f,
                       size, ink, AlignE::CENTRE, FontE::SEMIBOLD );
        else
        {
            const float small = std::max( 16.0f, want * 0.8f ) / m_ui.textScale();
            const float h     = m_ui.measureWrapped( label, room, small, FontE::SEMIBOLD );
            m_ui.drawWrapped( label, box.x + box.width * 0.5f, box.y + ( box.height - h ) * 0.5f, room, small, ink,
                              AlignE::CENTRE, FontE::SEMIBOLD );
        }
        if ( on )
            m_ui.icon( IconE::CHECK, { box.x + box.width - 26.0f, box.y + box.height * 0.5f }, 24.0f, theme::GoldText );
        if ( !hit )
            continue;
        if ( grid )
            s.m_mask ^= 1 << i;
        else
        {
            answer( i );
            return;
        }
    }
    if ( grid && m_ui.pill( { foot.m_x, foot.m_y + foot.m_h - k.m_pill, foot.m_w, k.m_pill },
         m_ui.text( "lesson.check" ),
                            PillE::PRIMARY, IconE::CHECK ) )
        answer( s.m_mask );
}

bool App::panelFeedback( RectT panel, bool &recount )
{
    SessionT                 &s     = m_session;
    const trainer::TaskT     &t     = s.m_task;
    const trainer::QuestionT &q     = t.m_questions[ s.m_question ];
    const bool                wide  = m_ui.layer() == CanvasE::LANDSCAPE;
    const LookT               k     = lookOf( wide );
    RectT                     in    = inset( panel, k.m_pad, k.m_pad );
    const int                 given = s.m_answers.empty() ? 0 : s.m_answers.back();
    const bool                right = s.m_lastRight;
    const bool canRecount = !right && countQuestion( q ) && !t.m_steps.empty() && !t.m_play;
    const RectT foot      = takeBottom( in, k.m_pill, 16.0f );

    std::vector<PieceT> pieces;
    const int           n = static_cast<int>( t.m_questions.size() );
    pieces.push_back( headingPiece( n > 1 ? m_ui.text( "lesson.heading.ask_of", { std::to_string( s.m_question + 1 ),
                                                                                 std::to_string( n ) } )
                                          : m_ui.text( "lesson.heading.ask" ),
                                    k.m_heading, theme::Mute ) );
    const bool quick = t.m_type == trainer::TaskTypeE::PLACEMENT && q.m_prompt == "q.card_value";
    pieces.push_back( textPiece( quick ? m_ui.text( "q.card_value_fast" ) : promptText( q ), k.m_body, theme::Soft,
                                 FontE::TITLE, k.m_small, 14.0f ) );
    const std::string words = situationText();
    if ( !words.empty() )
        pieces.push_back( textPiece( words, k.m_small, theme::Soft, FontE::TEXT, k.m_small - 3.0f, 14.0f ) );
    // The verdict: a mint chip, or an amber one with the right answer when it fits.
    const std::string truth = m_ui.text( "ui.answer", { answerText( q, q.m_answer ) } );
    if ( right )
    {
        const bool near = q.m_grade == trainer::GradeE::TOLERANCE || q.m_grade == trainer::GradeE::BET;
        pieces.push_back( chipPiece( m_ui.text( near ? "ui.near" : "ui.right" ),
                                     k.m_chip, ChipE::MINT, IconE::CHECK ) );
        if ( q.m_grade != trainer::GradeE::EXACT && q.m_kind == trainer::AnswerE::NUMBER )
            pieces.push_back( textPiece( truth, k.m_body, theme::Cream, FontE::SEMIBOLD ) );
    }
    else
    {
        const bool secret = s.m_kind == KindE::PUZZLE; // it may be tried again
        const bool fits   = !secret && m_ui.chipWidth( truth, IconE::ARROW_BACK_UP, k.m_chip ) <= in.m_w;
        pieces.push_back( chipPiece( fits ? truth : m_ui.text( "lesson.not_quite" ), k.m_chip, ChipE::AMBER,
                                     IconE::ARROW_BACK_UP ) );
        if ( !fits && !secret )
            pieces.push_back( textPiece( truth, k.m_body, theme::AmberText, FontE::SEMIBOLD ) );
        // Where several cards are right the answer is the number of the one chosen, the solution a mask.
        const bool one  = q.m_grade == trainer::GradeE::SET && q.m_kind == trainer::AnswerE::CHOICE;
        const int  mine = one ? ( given >= 0 && given < 31 ? 1 << given : 0 ) : given;
        pieces.push_back( textPiece( m_ui.text( "lesson.yours", { answerText( q, mine ) } ), k.m_small,
                          theme::Soft ) );
    }
    if ( !s.m_explain.empty() )
    {
        pieces.push_back( textPiece( s.m_explain, k.m_body, theme::Cream, FontE::TEXT, 0.0f, 14.0f ) );
        // The words of the explanation to look up: a chip each opens its glossary card.
        PieceT terms;
        terms.m_kind  = PieceT::KindE::TERMS;
        terms.m_terms = termsIn( s.m_explain );
        terms.m_size  = wide ? 44.0f : 52.0f;
        terms.m_gap   = 14.0f;
        if ( !terms.m_terms.empty() )
        {
            pieces.push_back( terms );
            // --screen holdterm: the first card opened, as from a tap (for pictures).
            if ( m_options.m_screen == "holdterm" && !m_termOpened )
            {
                m_glossaryCard = terms.m_terms.front();
                m_termOpened   = true;
            }
        }
    }
    // The probe on 240 (stage 9, Kassensturz): both counts side by side.
    if ( q.m_prompt == "q.watch" && s.m_question > 0 && t.m_questions[ s.m_question - 1 ].m_prompt == "q.watch" &&
         t.m_aids > 0 && s.m_answers.size() >= 2 )
    {
        const int a = s.m_answers[ s.m_answers.size() - 2 ], b = s.m_answers.back();
        pieces.push_back( chipPiece( m_ui.text( "ui.probe.sum", { std::to_string( a ), std::to_string( b ),
                                                                   std::to_string( a + b ) } ),
                                     k.m_chip, a + b == doko::DeckPoints ? ChipE::MINT : ChipE::AMBER, IconE::NONE ) );
    }
    if ( t.m_type == trainer::TaskTypeE::HAND_JUDGE && !t.m_histogram.empty() )
    {
        pieces.push_back( textPiece( m_ui.text( "ui.histogram" ), k.m_small, theme::Soft, FontE::TEXT, 0.0f, 6.0f ) );
        PieceT bars;
        bars.m_kind   = PieceT::KindE::BARS;
        bars.m_size   = wide ? 110.0f : 130.0f;
        bars.m_values = t.m_histogram;
        pieces.push_back( bars );
    }
    drawColumn( in, pieces );

    // „Nachzählen“ beside „Weiter“ when a count was not right.
    const float gap = 12.0f;
    RectT       go  = foot;
    if ( canRecount )
    {
        const float w = ( foot.m_w - gap ) * 0.5f;
        recount = m_ui.pill( { foot.m_x, foot.m_y, w, foot.m_h }, m_ui.text( "ui.recount" ), PillE::SECONDARY,
                             IconE::EYE ) ||
                  m_ui.padPressed( PadE::Y ) || m_ui.key( KEY_R );
        go = { foot.m_x + w + gap, foot.m_y, w, foot.m_h };
    }
    m_ui.preferFocus();
    const bool again = s.m_kind == KindE::PUZZLE && !right; // the puzzle: the same position once more
    return m_ui.pill( rectOf( go ), m_ui.text( again ? "puzzle.retry" : "ui.continue" ), PillE::PRIMARY,
                      again ? IconE::REFRESH : IconE::PLAYER_PLAY );
}

void App::playFrame( const LessonLayoutT &l, bool autoNow )
{
    SessionT             &s    = m_session;
    doko::Game           &g    = *s.m_game;
    trainer::TaskT       &t    = s.m_task;
    const bool            wide = l.m_wide;
    const LookT           k    = lookOf( wide );
    const doko::PartyView view( g, 0 );
    // --screen holdask and holdplay hold the autoplay at a question and at the player's card (the gamepad's pictures);
    // holdcall at the player's card when he may say Re or Kontra (the deals go on until one lets him).
    const std::string &hold = m_options.m_screen;
    // --screen holdguide holds the first game (E5) at the player's card once a trick has been explained.
    const bool held = ( hold == "holdask" && s.m_phase == PhaseE::ASK ) ||
                      ( hold == "holdplay" && s.m_phase == PhaseE::PLAY ) ||
                      ( hold == "holdguide" && s.m_phase == PhaseE::PLAY && !s.m_guide.empty() ) ||
                      ( hold == "holdcall" && s.m_phase == PhaseE::PLAY && !g.isOver() && g.toPlay() == 0 &&
                        g.mayCall( 0, doko::CallE::PARTY ) );
    autoNow = autoNow && !held;
    // --screen holddone and holdterm keep a right answer's feedback too (for pictures).
    const bool keep = hold == "holddone" || hold == "holdterm";
    if ( s.m_phase == PhaseE::ASK && autoNow )
    {
        m_autoAt                    = m_now + pause( 0.03, 1.5 );
        const trainer::QuestionT &q = t.m_questions[ s.m_question ];
        answer( hold == "holdwrong" ? wrongAnswer( q )
                : !fast() || GetRandomValue( 0, 9 ) < 9 ? q.m_answer
                                                        : q.m_answer + 1 );
        return;
    }

    // The stage: the chips, the trick, the seats with what is known of their parties, the hand.
    const bool showingLast = s.m_lastTrick && m_now < s.m_lastUntil;
    const bool playing     = s.m_phase == PhaseE::PLAY;
    RectT      area        = l.m_stage;
    std::vector<std::pair<std::string, ChipE>> chips;
    const int tricks = g.rules().trickCount();
    // The first game (E5) numbers the trick on the table: the one just finished while it lies there.
    const bool lying = t.m_guided && ( showingLast || ( !playing && g.current().m_played == 0 ) ) &&
                       !g.tricks().empty();
    chips.push_back( { m_ui.text( "lesson.trick_of",
                                  { std::to_string( std::min( g.trickIndex() + ( lying ? 0 : 1 ), tricks ) ),
                                    std::to_string( tricks ) } ),
                       ChipE::NEUTRAL } );
    // The first game (E5): the Augen of both parties stand there, nobody has to count them.
    if ( t.m_guided )
        chips.push_back( { m_ui.text( "e5.points", { std::to_string( g.pointsOf( doko::PartyE::RE ) ),
                                                     std::to_string( g.pointsOf( doko::PartyE::KONTRA ) ) } ),
                           ChipE::GOLDEN } );
    // Aids (stage 7): both parties' points, then only the last trick.
    else if ( t.m_aids >= 2 )
    {
        const std::string we   = std::to_string( g.pointsOf( g.partyOf( 0 ) ) );
        const std::string they = std::to_string( g.pointsOf( doko::other( g.partyOf( 0 ) ) ) );
        chips.push_back( { m_ui.text( "ui.points_both", { we, they } ), ChipE::GOLDEN } );
    }
    else if ( t.m_aids == 1 && !g.tricks().empty() )
        chips.push_back( { m_ui.text( "ui.last_trick", { std::to_string( g.tricks().back().points() ) } ),
                           ChipE::NEUTRAL } );
    // The announcements as at the table (who made the last of each party); not while a question is open (they tell
    // the parties).
    for ( const doko::PartyE p : { doko::PartyE::RE, doko::PartyE::KONTRA } )
    {
        if ( !playing || g.calls( p ) == doko::CallE::NONE )
            continue;
        int who = -1;
        for ( const doko::CallEventT &e : g.callEvents() )
            who = e.m_party == p ? e.m_player : who;
        const std::string what = m_ui.text( "party.call." + std::to_string( static_cast<int>( p ) ) + "." +
                                            std::to_string( static_cast<int>( g.calls( p ) ) ) );
        const std::string by = who < 0 ? "" : m_ui.text( "seat." + std::to_string( who ) );
        chips.push_back( { who < 0 ? what : m_ui.text( "free.chip_by", { what, by } ),
                           p == doko::PartyE::RE ? ChipE::GOLDEN : ChipE::NEUTRAL } );
    }
    if ( s.m_noticeAt >= 0.0 && m_now - s.m_noticeAt < 3.5 && !s.m_notice.empty() )
        chips.push_back( { s.m_notice, ChipE::GOLDEN } );
    stageChips( area, chips );
    const float widest = l.m_handWidest, narrowest = l.m_handNarrowest;
    const RectT handArea = takeBottom( area, widest * CardRatio + 12.0f + 26.0f, 6.0f );
    // The first game (E5): the others' hands lie open above the trick, with their parties.
    if ( t.m_open )
    {
        trainer::StepT open;
        open.m_view.m_shown  = true;
        open.m_view.m_leader = g.current().m_leader;
        for ( int seat = 1; seat < doko::PlayerCount; ++seat )
            open.m_view.m_hands[ seat ] = trainer::sortHand( g.hand( seat ), g.type() );
        const float table = drawPlayView( open, area );
        if ( table > 0.0f )
            takeTop( area, table, 10.0f );
    }
    // E5: while who takes the trick just finished is still to be asked or answered, its winning card does not glow.
    const bool askWinner = t.m_guided && s.m_phase != PhaseE::FEEDBACK &&
                           s.m_question < static_cast<int>( t.m_questions.size() ) &&
                           t.m_questions[ s.m_question ].m_compute == "trick_winner" &&
                           t.m_questions[ s.m_question ].m_afterStep == g.trickIndex() - 1;
    std::array<int, doko::PlayerCount> parties;
    // The parties as far as the player knows them; not while a question is open (it may ask for them).
    for ( int seat = 0; seat < doko::PlayerCount; ++seat )
        parties[ seat ] = playing && view.partyOf( seat ).has_value() ? static_cast<int>( *view.partyOf( seat ) ) : -1;
    const int turn = playing && !g.isOver() ? g.toPlay() : -1;
    // The trick just finished; while a question is open between two tricks, the last one stays on the table. Cards
    // to mark take its place.
    const bool lastStays = !playing && g.current().m_played == 0 && !g.tricks().empty();
    const trainer::QuestionT *open = !playing && s.m_question < static_cast<int>( t.m_questions.size() )
                                         ? &t.m_questions[ s.m_question ]
                                         : nullptr;
    if ( open && open->m_kind == trainer::AnswerE::GRID && isCardChoice( *open ) )
        stageGrid( area, *open );
    else if ( showingLast || lastStays )
    {
        const doko::TrickT &last = showingLast ? *s.m_lastTrick : g.tricks().back();
        stageTrick( area, { last.m_cards.begin(), last.m_cards.end() }, last.m_leader, 4,
                    askWinner ? -1 : last.m_winner, false, parties.data(), turn, false );
    }
    else
        stageTrick( area, { g.current().m_cards.begin(), g.current().m_cards.end() }, g.current().m_leader,
                    g.current().m_played, -1, false, parties.data(), turn, false );
    const bool                    mine  = playing && g.toPlay() == 0 && !showingLast && !g.isOver();
    const std::vector<doko::Card> legal = mine ? g.legal() : std::vector<doko::Card>();
    // E5 without its help: every card may be tapped, and a card that may not be played says why.
    const bool                    guess = t.m_guided && t.m_aids == 0 && mine;
    std::vector<bool>            &raised = s.m_widget.m_raised;
    raised.resize( g.hand( 0 ).size(), false );
    const FanT fan = fanLayout( static_cast<int>( g.hand( 0 ).size() ), handArea, widest, narrowest );
    const int  hit = freeHand( g.hand( 0 ), fan, guess ? g.hand( 0 ) : legal, raised, g, nullptr,
                               playing && s.m_widget.m_markMode );
    // A sentence of the Einstieg with its values.
    auto whyText = [&]( const trainer::WhyT &why )
    {
        std::vector<std::string> args;
        for ( const std::string &a : why.m_args )
            args.push_back( argText( a ) );
        return m_ui.text( why.m_key, args );
    };

    // The panel.
    const Rectangle panel = rectOf( l.m_panel );
    if ( s.m_phase == PhaseE::FEEDBACK )
        m_ui.feedbackGlow( panel, 22.0f, s.m_lastRight, static_cast<float>( m_now - s.m_shownAt ) );
    m_ui.glass( panel, 22.0f, GlassE::PLAIN );
    if ( s.m_phase == PhaseE::ASK )
    {
        panelAsk( l.m_panel, -1 );
        lessonHints( l, t.m_questions[ s.m_question ].m_kind == trainer::AnswerE::NUMBER, false );
        return;
    }
    if ( s.m_phase == PhaseE::FEEDBACK )
    {
        bool       recount = false;
        const bool go      = panelFeedback( l.m_panel, recount );
        lessonHints( l, false, false );
        const bool quick = s.m_lastRight && !keep && m_now - s.m_shownAt > ( fast() ? 0.03 : 0.7 );
        if ( quick || go || autoNow )
        {
            m_autoAt = m_now + pause( 0.03, 1.6 );
            ++s.m_question;
            s.m_phase = PhaseE::PLAY;
            if ( g.isOver() && s.m_question >= static_cast<int>( t.m_questions.size() ) )
                finishTask();
        }
        return;
    }

    // Playing: whose turn, when the next question comes, the announcement, the marks of „Umstecken“.
    RectT in = inset( l.m_panel, k.m_pad, k.m_pad );
    const std::string callName = m_ui.text( "party." + std::to_string( static_cast<int>( g.partyOf( 0 ) ) ) );
    const bool        call     = !t.m_guided && g.mayCall( 0, doko::CallE::PARTY ); // E5: no announcements
    if ( call )
    {
        // The main action, but not for Enter (as at the free game's table): Enter plays the card chosen, it must not
        // announce by mistake.
        const RectT foot = takeBottom( in, k.m_pill, 12.0f );
        m_ui.notPrimary();
        if ( m_ui.pill( rectOf( foot ), m_ui.text( "ui.call", { callName } ), PillE::PRIMARY, IconE::MICROPHONE ) )
            g.call( 0, doko::CallE::PARTY );
    }
    const float wh = widgetHeight( in.m_w );
    if ( wh > 0.0f )
        drawWidget( takeBottom( in, wh, 14.0f ) );
    std::vector<PieceT> pieces;
    pieces.push_back( headingPiece( m_ui.text( "lesson.heading.play" ), k.m_heading ) );
    if ( !g.isOver() )
        pieces.push_back( textPiece( mine ? m_ui.text( m_picked ? "hand.again" : "lesson.play.mine" )
                                          : m_ui.text( "lesson.play.theirs",
                                                       { m_ui.text( "seat." + std::to_string( g.toPlay() ) ) } ),
                                     k.m_body + 2.0f, mine ? theme::TitleGold : theme::Cream, FontE::SEMIBOLD,
                                     k.m_body - 2.0f ) );
    pieces.push_back( textPiece( m_ui.text( "lesson.play.party", { callName } ), k.m_body, theme::Cream, FontE::TEXT,
                                 k.m_small ) );
    if ( t.m_guided )
    {
        // E5: which cards may be played (the first stage), and why the last trick went where it went.
        if ( mine && t.m_aids > 0 )
        {
            const doko::Card *led = g.current().m_played > 0 ? &g.current().m_cards[ 0 ] : nullptr;
            pieces.push_back( textPiece( whyText( trainer::followWhy( g.hand( 0 ), led, g.type() ) ), k.m_body,
                                         theme::GoldText, FontE::TEXT, k.m_small ) );
        }
        if ( !s.m_guide.empty() && s.m_guideTrick == g.trickIndex() - 1 )
        {
            pieces.push_back( headingPiece( m_ui.text( "e5.last." + std::to_string( g.tricks().back().m_winner ) ),
                                            k.m_heading, theme::Mute ) );
            pieces.push_back( textPiece( s.m_guide, k.m_small, theme::Cream, FontE::TEXT, k.m_small - 2.0f ) );
        }
    }
    if ( s.m_question < static_cast<int>( t.m_questions.size() ) )
        pieces.push_back( textPiece( m_ui.text( "lesson.play.next",
                                                { std::to_string( t.m_questions[ s.m_question ].m_afterStep + 1 ) } ),
                                     k.m_small, theme::Soft, FontE::TEXT, k.m_small - 2.0f ) );
    drawColumn( in, pieces );
    lessonHints( l, false, mine );

    // A question due now: after its trick, read its answer from the game.
    if ( !showingLast && s.m_question < static_cast<int>( t.m_questions.size() ) &&
         t.m_questions[ s.m_question ].m_afterStep < g.trickIndex() )
    {
        trainer::QuestionT &q = t.m_questions[ s.m_question ];
        trainer::computeQuestion( q, g );
        s.m_phase             = PhaseE::ASK;
        s.m_entry.clear();
        s.m_mask    = 0;
        s.m_askedAt = m_now;
        return;
    }
    if ( g.isOver() && !showingLast )
    {
        finishTask();
        return;
    }
    if ( showingLast )
        return;
    if ( mine )
    {
        doko::Card card = legal.front();
        bool       play = false;
        if ( autoNow )
        {
            doko::Rng rng( static_cast<std::uint64_t>( m_now * 1000.0 ) );
            card = doko::botCard( g, doko::BotStyleT(), rng );
            play = true;
        }
        else if ( hit >= 0 )
        {
            if ( s.m_widget.m_markMode )
                raised[ hit ] = !raised[ hit ];
            else if ( std::find( legal.begin(), legal.end(), g.hand( 0 )[ hit ] ) != legal.end() )
            {
                card = g.hand( 0 )[ hit ];
                play = true;
                raised.erase( raised.begin() + hit );
            }
            else if ( guess )
            {
                // Not allowed: the group that must be followed, a moment over the stage.
                const int group = doko::followGroup( g.current().m_cards[ 0 ], g.type() );
                s.m_notice      = m_ui.text( "e5.not_allowed", { m_ui.text( "suit." + std::to_string( group ) ) } );
                s.m_noticeAt    = m_now;
                m_ui.soundWrong();
            }
        }
        if ( !play )
            return;
        g.play( card );
        m_ui.soundCard();
        m_autoAt = m_now + pause( 0.02, 1.6 );
    }
    else if ( m_now >= s.m_botAt || fast() )
    {
        trainer::botTurn( t, g ); // without announcements in the first game (E5)
        m_ui.soundCard();
    }
    else
        return;
    s.m_botAt = m_now + pause( 0.5, 1.0 );
    if ( g.current().m_played == 0 )
    {
        s.m_lastTrick = g.tricks().back();
        s.m_lastUntil = m_now + ( fast() ? 0.0 : 1.1 );
        if ( t.m_guided )
        {
            // E5: a sentence on the trick, unless who takes it is asked now (then the answer explains it).
            const int  index = g.trickIndex() - 1;
            const bool asked = s.m_question < static_cast<int>( t.m_questions.size() ) &&
                               t.m_questions[ s.m_question ].m_compute == "trick_winner" &&
                               t.m_questions[ s.m_question ].m_afterStep == index;
            s.m_guide      = asked ? std::string()
                                   : whyText( trainer::trickWhy( s.m_lastTrick->m_cards, g.type(), g.rules() ) );
            s.m_guideTrick = index;
        }
        widgetTrick( trainer::StepT{ trainer::StepKindE::TRICK,
                                     { s.m_lastTrick->m_cards.begin(), s.m_lastTrick->m_cards.end() },
                                     s.m_lastTrick->m_leader, s.m_lastTrick->m_winner } );
    }
}

void App::drawRecount( const LessonLayoutT &l )
{
    SessionT             &s    = m_session;
    const trainer::TaskT &t    = s.m_task;
    const bool            wide = l.m_wide;
    const LookT           k    = lookOf( wide );
    const std::string who = t.m_type == trainer::TaskTypeE::RUNNING_SUM ? m_ui.text( "seat.0" )
                            : t.m_type == trainer::TaskTypeE::SIDE_SUM
                                ? m_ui.text( "seat.0" ) + " + " + m_ui.text( "seat.2" )
                                : m_ui.text( "party." + std::to_string( t.m_counted ) );
    // The tricks up to the question, a row each: the cards (the counted ones bright), the value, the running sum.
    const int upTo = std::min( t.m_questions[ s.m_question ].m_afterStep, static_cast<int>( t.m_steps.size() ) - 1 );
    std::vector<int> shown;
    for ( int i = 0; i <= upTo; ++i )
        if ( t.m_steps[ i ].m_cards.size() >= 2 )
            shown.push_back( i );
    const int   count   = static_cast<int>( shown.size() );
    const int   cols    = wide && count > 7 ? 2 : 1;
    const int   perCol  = std::max( 1, ( count + cols - 1 ) / cols );
    const RectT area    = l.m_stage;
    const float colW    = ( area.m_w - ( cols - 1 ) * 24.0f ) / cols;
    const float rowH    = std::min( wide ? 96.0f : 90.0f, area.m_h / perCol );
    const float cardH   = rowH - 10.0f, cardW = cardH / CardRatio;
    const float text    = std::min( wide ? 30.0f : 32.0f, rowH * 0.4f );
    int         sum     = 0;
    for ( int r = 0; r < count; ++r )
    {
        const trainer::StepT &st    = t.m_steps[ shown[ r ] ];
        const int             value = doko::points( st.m_cards );
        if ( st.m_counted )
            sum += value;
        const float x = area.m_x + ( r / perCol ) * ( colW + 24.0f ) + 8.0f;
        const float y = area.m_y + ( r % perCol ) * rowH + 4.0f;
        if ( r % 2 == 0 )
            DrawRectangleRounded( { x - 8.0f, y - 4.0f, colW, rowH }, 0.3f, 8, Color{ 255, 255, 255, 10 } );
        for ( size_t c = 0; c < st.m_cards.size(); ++c )
            m_ui.drawCard( st.m_cards[ c ], { x + c * ( cardW + 4.0f ), y + 1.0f, cardW, cardH },
                           st.m_counted ? WHITE : Dimmed );
        const float at = x + 4.0f * ( cardW + 4.0f ) + 20.0f;
        const float cy = y + ( rowH - 8.0f - text ) * 0.5f;
        m_ui.draw( std::to_string( value ), at, cy, text, st.m_counted ? theme::Cream : theme::Mute, AlignE::LEFT,
                   FontE::MEDIUM );
        m_ui.draw( st.m_counted ? "= " + std::to_string( sum ) : "–", at + text * 2.6f, cy, text,
                   st.m_counted ? theme::GoldText : theme::Mute, AlignE::LEFT, FontE::SEMIBOLD );
    }
    m_ui.glass( rectOf( l.m_panel ), 22.0f, GlassE::PLAIN );
    RectT       in   = inset( l.m_panel, k.m_pad, k.m_pad );
    const RectT foot = takeBottom( in, k.m_pill, 12.0f );
    drawColumn( in, { headingPiece( m_ui.text( "lesson.heading.recount" ), k.m_heading ),
                      textPiece( m_ui.text( "ui.recount.title", { who } ), k.m_body + 2.0f, theme::Cream, FontE::MEDIUM,
                                 k.m_small ),
                      chipPiece( m_ui.text( "lesson.recount.sum", { std::to_string( sum ) } ), k.m_chip,
                                 ChipE::GOLDEN ),
                      textPiece( m_ui.text( "lesson.recount.note" ), k.m_small, theme::Soft, FontE::TEXT,
                                 k.m_small - 3.0f ) } );
    m_ui.preferFocus();
    if ( m_ui.pill( rectOf( foot ), m_ui.text( "lesson.recount.back" ), PillE::PRIMARY, IconE::ARROW_BACK_UP ) )
        s.m_phase = PhaseE::FEEDBACK;
    lessonHints( l, false, false );
}

void App::result()
{
    const SessionT     &s    = m_session;
    const LessonLayoutT l    = lessonLayout( m_ui.fit() );
    const bool          wide = l.m_wide;
    const LookT         k    = lookOf( wide );
    if ( lessonHead( l, false ) )
        return;
    const int  points = trainer::sessionPoints( s.m_right, s.m_done );
    const int  level  = trainer::winLevel( points );
    const bool lesson = s.m_kind == KindE::LESSON && s.m_lesson != "A0";
    // A session of one task with many questions (the placement): counted by its questions.
    const auto &qs       = s.m_task.m_questions;
    const bool  byAnswer = s.m_total == 1 && qs.size() > 1 && !s.m_answers.empty();
    std::vector<BandE> parts;
    int                rightCount = s.m_right, count = s.m_done;
    if ( byAnswer )
    {
        rightCount = 0;
        count      = static_cast<int>( std::min( qs.size(), s.m_answers.size() ) );
        for ( int i = 0; i < count; ++i )
        {
            const bool ok = trainer::isRight( qs[ i ], s.m_answers[ i ] );
            rightCount += ok ? 1 : 0;
            parts.push_back( ok ? BandE::RIGHT : BandE::CLOSE );
        }
    }
    else
        for ( const int r : s.m_results )
            parts.push_back( r ? BandE::RIGHT : BandE::CLOSE );
    // Landscape: the score at the left, what comes next at the right; portrait: one below the other.
    RectT score, next;
    if ( wide )
    {
        const std::vector<RectT> c = columns( l.m_intro, { 1.15f, 1.0f }, 20.0f );
        score = c[ 0 ];
        next  = c[ 1 ];
    }
    else
    {
        const std::vector<RectT> r = rows( l.m_intro, { 1.0f, 1.25f }, 16.0f );
        score = r[ 0 ];
        next  = r[ 1 ];
    }

    // The score.
    m_ui.glass( rectOf( score ), 24.0f, GlassE::PLAIN );
    RectT               in = inset( score, k.m_pad + 6.0f, k.m_pad + 4.0f );
    std::vector<PieceT> pieces;
    const float         big = wide ? 42.0f : 46.0f;
    std::string share;
    if ( s.m_kind == KindE::DAILY && s.m_dailyAnswers.size() >= 2 )
    {
        char              date[ 32 ];
        const std::time_t now = std::time( nullptr );
        std::strftime( date, sizeof( date ), "%d.%m.%Y", std::localtime( &now ) );
        auto        tag = [&]( int i )
        {
            return std::to_string( s.m_dailyAnswers[ i ] ) +
                   ( trainer::isRight( qs[ i ], s.m_dailyAnswers[ i ] ) ? " (richtig)" : " (daneben)" );
        };
        share = m_ui.text( "daily.share", { date, tag( 0 ), tag( 1 ) } );
    }
    else if ( s.m_kind == KindE::PUZZLE && s.m_puzzle )
        share = puzzleShare();
    if ( !share.empty() )
    {
        pieces.push_back( headingPiece( m_ui.text( "result.score" ), k.m_heading ) );
        pieces.push_back( textPiece( share, k.m_body + 2.0f, theme::Cream, FontE::MEDIUM, k.m_small ) );
        const RectT foot = takeBottom( in, k.m_pill, 12.0f );
        if ( m_ui.pill( rectOf( foot ), m_ui.text( "result.copy" ), PillE::SECONDARY, IconE::USERS ) )
        {
            shareText( share );
        }
    }
    else if ( s.m_done > 0 )
    {
        // At the foot: the session's tasks as the band of the head, right ones in mint.
        const float band = wide ? 12.0f : 14.0f;
        const RectT foot = takeBottom( in, k.m_heading * 1.8f + band + 12.0f + k.m_body * 1.2f, 14.0f );
        m_ui.heading( m_ui.text( "result.tasks" ), foot.m_x, foot.m_y, k.m_heading, theme::Mute );
        m_ui.progressBand( { foot.m_x, foot.m_y + k.m_heading * 1.8f, foot.m_w, band }, parts );
        m_ui.draw( m_ui.text( "result.right_line", { std::to_string( rightCount ), std::to_string( count ) } ),
                   foot.m_x, foot.m_y + k.m_heading * 1.8f + band + 12.0f, k.m_body, theme::Soft );
    }
    if ( share.empty() && lesson )
    {
        pieces.push_back( headingPiece( m_ui.text( "result.score" ), k.m_heading ) );
        pieces.push_back( textPiece( m_ui.text( "result.points", { std::to_string( points ) } ), big,
                                     theme::TitleGold, FontE::TITLE, big - 10.0f, 10.0f ) );
        pieces.push_back( textPiece( m_ui.text( "win." + std::to_string( level ) ), wide ? 26.0f : 30.0f,
                                     level > 0 ? theme::GoldText : theme::AmberText, FontE::SEMIBOLD, k.m_body,
                                         16.0f ) );
        pieces.push_back( textPiece( m_ui.text( "say." + std::to_string( place() ) + "." + std::to_string( level ) ),
                                     k.m_body, theme::Soft, FontE::TEXT, k.m_small ) );
        // Now and then one of the table's habits (PLAN 5, the story).
        const int habit = static_cast<int>( ( s.m_done * 7 + s.m_right * 3 + place() ) % 6 );
        const std::string quirk = "quirk." + std::to_string( place() ) + "." + std::to_string( habit );
        if ( habit < 3 )
            pieces.push_back( textPiece( m_ui.text( quirk ), k.m_small, theme::Mute, FontE::TEXT, k.m_small - 2.0f ) );
        if ( s.m_bets > 0 )
        {
            const int bets = static_cast<int>( 100.0 * s.m_betScore / s.m_bets );
            pieces.push_back(
                chipPiece( m_ui.text( "ui.score", { std::to_string( bets ) } ), k.m_chip, ChipE::GOLDEN ) );
        }
    }
    else if ( share.empty() )
    {
        // The probe, the placement, a repetition, a training, „Meine Fehler“: how many were right.
        pieces.push_back( headingPiece( m_ui.text( "result.score" ), k.m_heading ) );
        pieces.push_back( textPiece( m_ui.text( "result.right_of", { std::to_string( rightCount ),
                                                                     std::to_string( count ) } ),
                                     big, theme::TitleGold, FontE::TITLE, big - 10.0f, 10.0f ) );
        pieces.push_back( textPiece( m_ui.text( s.m_kind == KindE::PROBE ? "result.exact" : "result.right" ),
                                     wide ? 24.0f : 28.0f, theme::GoldText, FontE::SEMIBOLD, k.m_body ) );
    }
    drawColumn( in, pieces );

    // What comes next: the stage reached as a ring, the messages, the actions.
    if ( m_celebrateAt >= 0.0 )
    {
        // The passed stage: the panel glows gold a moment.
        const float glow = static_cast<float>( std::max( 0.0, 1.0 - ( m_now - m_celebrateAt ) / 1.5 ) );
        m_ui.shadow( rectOf( next ), 24.0f, 26.0f, 0.9f * glow, 0.0f, theme::Gold );
    }
    m_ui.glass( rectOf( next ), 24.0f, s.m_passed ? GlassE::GOLDEN : GlassE::PLAIN );
    in = inset( next, k.m_pad + 6.0f, k.m_pad + 4.0f );
    const bool more = s.m_kind == KindE::LESSON && s.m_lesson != "A0" && !m_course.mastered( s.m_lesson );
    const bool seen = s.m_played && m_lastPlayed;
    // The actions at the foot: the review of the game played, another session (the main action) or back.
    const float gap     = 12.0f;
    const int   actions = 1 + ( more ? 1 : 0 ) + ( seen ? 1 : 0 );
    RectT       foot    = takeBottom( in, actions * k.m_pill + ( actions - 1 ) * gap, 16.0f );
    m_ui.heading( m_ui.text( "result.next" ), in.m_x, in.m_y, k.m_heading, theme::GoldText );
    takeTop( in, k.m_heading * 1.8f, 0.0f );
    const float ringR = wide ? 44.0f : 46.0f;
    if ( const trainer::LessonT *lessonOf = trainer::findLesson( s.m_lesson ); lessonOf && s.m_kind == KindE::LESSON )
    {
        const int  rungs    = std::max<int>( 1, static_cast<int>( lessonOf->m_rungs.size() ) );
        const bool mastered = m_course.mastered( s.m_lesson );
        const int  rung     = std::min( m_course.state( s.m_lesson ).m_rung + 1, rungs );
        const Vector2 c     = { in.m_x + ringR, in.m_y + ringR + 2.0f };
        m_ui.progressRing( c, ringR, mastered ? 1.0f : static_cast<float>( rung ) / rungs,
                           mastered ? "" : std::to_string( rung ) + "/" + std::to_string( rungs ) );
        if ( mastered )
            m_ui.icon( IconE::CHECK, c, ringR * 0.9f, theme::Mint );
        const float tx = c.x + ringR + 18.0f, tw = in.m_x + in.m_w - tx;
        const std::string name = m_ui.text( "lesson." + s.m_lesson );
        m_ui.draw( name, tx, c.y - 30.0f, m_ui.fitted( name, wide ? 24.0f : 28.0f, tw, FontE::SEMIBOLD ), theme::Cream,
                   AlignE::LEFT, FontE::SEMIBOLD );
        const std::string state = status( s.m_lesson );
        m_ui.draw( state, tx, c.y + 4.0f, m_ui.fitted( state, k.m_body, tw ),
                   mastered ? theme::MintText : theme::Soft );
        takeTop( in, 2.0f * ringR + 20.0f, 0.0f );
    }
    else if ( s.m_done > 0 )
    {
        const Vector2 c = { in.m_x + ringR, in.m_y + ringR + 2.0f };
        m_ui.progressRing( c, ringR, static_cast<float>( s.m_right ) / s.m_done,
                           std::to_string( s.m_right ) + "/" + std::to_string( s.m_done ) );
        const std::string name = sessionTitle();
        m_ui.draw( name, c.x + ringR + 18.0f, c.y - 14.0f,
                   m_ui.fitted( name, wide ? 24.0f : 28.0f, in.m_w - 2.0f * ringR - 18.0f, FontE::SEMIBOLD ),
                   theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
        takeTop( in, 2.0f * ringR + 20.0f, 0.0f );
    }
    pieces.clear();
    for ( const std::string &m : s.m_messages )
        pieces.push_back( textPiece( m, k.m_body, m == m_ui.text( "msg.passed" ) ? theme::MintText : theme::Cream,
                                     FontE::MEDIUM, k.m_small, 10.0f ) );
    drawColumn( in, pieces );
    float y = foot.m_y;
    if ( seen )
    {
        if ( m_ui.pill( { foot.m_x, y, foot.m_w, k.m_pill }, m_ui.text( "review.open" ), PillE::SECONDARY,
                        IconE::CHART_LINE ) )
        {
            openReview( *m_lastPlayed, ScreenE::RESULT );
            return;
        }
        y += k.m_pill + gap;
    }
    if ( more )
    {
        m_ui.preferFocus();
        if ( m_ui.pill( { foot.m_x, y, foot.m_w, k.m_pill }, m_ui.text( "result.again" ), PillE::PRIMARY,
                        IconE::PLAYER_PLAY ) )
            startSession( s.m_lesson );
        y += k.m_pill + gap;
    }
    if ( !more )
        m_ui.preferFocus();
    lessonHints( l, false, false );
    if ( m_ui.pill( { foot.m_x, y, foot.m_w, k.m_pill }, m_ui.text( "ui.back" ),
         more ? PillE::SECONDARY : PillE::PRIMARY,
                    IconE::CHEVRON_LEFT ) ||
         ( m_options.m_autoplay && m_now > m_autoAt && m_options.m_screen != "holdresult" ) )
    {
        m_screen = ScreenE::HOME;
        m_autoAt = m_now + pause( 0.05, 3.0 );
    }
}

} // namespace app
