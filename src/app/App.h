/** @file App.h
 *  @brief The screens of the trainer: the first start, the home screen with its five areas (Lernen, Spielen, Kladde,
 *         Statistik, Mehr with the settings), a session (watching, playing, answering), its result, the free game, the
 *         review of a game, the evening log and „Blatt eingeben“.
 *  @author DokoCount
 */
#pragma once

#include "app/Layout.h"
#include "app/Ui.h"

#include "trainer_core/Profiles.h"
#include "trainer_core/Puzzle.h"
#include "trainer_core/ShareCode.h"
#include "trainer_core/Analysis.h"
#include "trainer_core/Course.h"
#include "trainer_core/Explain.h"
#include "trainer_core/Glossary.h"
#include "trainer_core/Goal.h"
#include "trainer_core/Learner.h"
#include "trainer_core/Recommend.h"

#include "doko_core/Game.h"
#include "doko_core/Round.h"

#include <future>
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace app
{

/** What the command line asks for. */
struct OptionsT
{
    bool        m_mute     = false; ///< no sound device
    int         m_frames   = 0;     ///< quit after so many frames (0: run until closed)
    std::string m_shot;             ///< write the last frame here as a PNG
    std::string m_profile;          ///< the progress file (empty: the user's folder)
    bool        m_autoplay = false; ///< a simulated learner plays through the course
    std::string m_lesson;           ///< start straight in this lesson ("probe", "daily" too)
    std::string m_screen;           ///< start on this screen ("kladde", "log", "settings", "intro"; main.cpp)
    int         m_width    = 540;   ///< the window's width on Windows
    int         m_height   = 960;   ///< the window's height on Windows
    bool        m_sized    = true;  ///< --size was given (else the desktop opens a landscape window, see main.cpp)
    std::string m_pad;              ///< gamepad steps for pictures of the focus (Ui::setPadScript())
    std::string m_keys;             ///< keyboard steps (Ui::setKeyScript(), parseKeyScript())
    std::string m_taps;             ///< pointer steps (Ui::setPointerScript(), parsePointerScript())
    std::string m_record;           ///< record a video's frames into this folder (Record.h); implies the autoplay
    int         m_seconds  = 10;    ///< recording: the longest it runs, in seconds of the app's clock
    int         m_fps      = 30;    ///< recording: frames a second; the app's clock advances 1 / m_fps a frame
    std::string m_until;            ///< recording: stop earlier, "result:<s>" or "detail:<s>" (s seconds after it)
    std::string m_from;             ///< recording: no frames before result, review, detail, ask, tip or game:n
    std::shared_ptr<const trainer::ProgressT> m_before; ///< after a change of profile: the progress of the one before
                                                        ///< (the loudness for a new profile, the device's tempo)

    /** @brief Whether a script drives the input without the simulated learner (--keys, --taps, or --pad without
     *         --autoplay): the window is hidden, the clock runs on a fixed step, the deals are fixed.
     *  @return true then
     */
    bool scripted() const { return !m_autoplay && ( !m_keys.empty() || !m_taps.empty() || !m_pad.empty() ); }

    /** @brief Whether the run is automatic (the autoplay or a script): hidden, on a fixed step, with fixed deals.
     *  @return true then
     */
    bool automatic() const { return m_autoplay || scripted(); }
};

/** The screens. */
enum class ScreenE
{
    TITLE,    ///< the title picture at every start (Screens.cpp)
    INTRO,    ///< the first start: three pages (Screens.cpp)
    HOME,     ///< the home screen: the area of m_area (Lernen, Spielen, Kladde, Statistik, Mehr; Home.cpp)
    SESSION,  ///< a session's tasks
    RESULT,   ///< a session's result
    LOG,      ///< the evening log (Screens.cpp)
    FREE,     ///< a free game with the full rules
    REVIEW,   ///< the review of a game the player played (Review.cpp)
    NAME,      ///< the name of a profile (ProfileView.cpp)
    CODE,      ///< the code of a game somebody shares (CodeEntry.cpp)
    HANDENTRY, ///< a hand from the real table, tapped in and judged (HandEntry.cpp)
    BAUSTEINE  ///< the sample of the building blocks of 1.4 (--screen bausteine; not in the menus, Bausteine.cpp)
};

/** The five areas of the home screen, in the order of the rail (docs/PLAN_1.4.md section 3). */
enum class AreaE
{
    LEARN,  ///< Lernen: the recommendation, the small cards, the courses (and a course's lessons)
    PLAY,   ///< Spielen: the free game and its choices, the game of the day
    KLADDE, ///< Kladde: the hit rates, the overview, the charts, the badges (Notebook.cpp)
    STATS,  ///< Statistik: the rating, the counting curve, the error profile, the characters, the games (Notebook.cpp)
    MORE,   ///< Mehr: the settings, the evening log, Blatt eingeben, the manual, the credits
    COUNT   ///< the number of areas
};

/** What a confirmation dialog asks (docs/PLAN_1.4.md section 6). */
enum class ConfirmE
{
    NONE,         ///< no dialog
    LEAVE_GAME,   ///< leave a running free game (it is saved and goes on later)
    LEAVE_LESSON, ///< leave a session in progress (the task begun does not count)
    DELETE_PROFILE, ///< delete a profile with all its progress
    QUIT,         ///< close the app (from the home areas and the title)
    CALL          ///< make the announcement chosen by its key (A at the table)
};

/** The pages of the area „Mehr“ besides the settings. */
enum class MorePageE
{
    MAIN,     ///< the entries and the settings
    MANUAL,   ///< where the manual is
    CREDITS,  ///< where the parts of the app come from
    TEMPO,    ///< „Tempo messen“: how fast this device reckons (TempoView.cpp)
    PROFILES, ///< the profiles of this device (ProfileView.cpp)
    GLOSSARY  ///< „Begriffe und Regeln“: the glossary's cards in their groups (Glossary.cpp)
};

/** Where a task stands. */
enum class PhaseE
{
    INTRO,    ///< a technique's introduction
    SHOW,     ///< a step is shown; a trick waits to be turned or runs by itself
    PLAY,     ///< the player plays a game
    ASK,      ///< a question waits for its answer
    FEEDBACK, ///< right or wrong is shown
    RECOUNT   ///< "Nachzählen": the tricks again with their values
};

/** What a session is. */
enum class KindE
{
    LESSON, ///< tasks of one lesson
    PROBE,  ///< the probe: six fixed tasks
    DAILY,  ///< the game of the day
    REPEAT, ///< the repetition of due items
    DRILL,  ///< the training of one kind of mistake
    MISTAKES, ///< „Meine Fehler“: positions from the player's own games
    PUZZLE    ///< the puzzle of the day: the last tricks played out against the best play
};

/** The state of a memory technique's widget during a task. */
struct WidgetT
{
    int                        m_balance = 0;     ///< Waage: the deviation entered so far
    std::map<std::string, int> m_counters;        ///< Zählwerk: the wheels (card code to copies still out)
    std::array<int, 3>         m_bars    = {};    ///< Was fehlt mir: plain cards still out per suit
    std::array<bool, 6>        m_broken  = {};    ///< Porzellanladen: which of the six pieces are broken
    std::vector<bool>          m_raised;          ///< Umstecken: the raised cards of the hand
    bool                       m_markMode = false; ///< Umstecken: taps raise cards instead of playing them
};

/** One session: a row of tasks. */
struct SessionT
{
    KindE                    m_kind      = KindE::LESSON; ///< lesson, probe or game of the day
    std::string              m_lesson;                    ///< the lesson
    std::vector<trainer::TaskT> m_queue;                  ///< probe: the tasks still to come
    int                      m_total     = 0;             ///< tasks in the session
    int                      m_done      = 0;             ///< tasks finished
    int                      m_right     = 0;             ///< of them right
    trainer::TaskT           m_task;                      ///< the task running
    int                      m_step      = 0;             ///< the step shown
    int                      m_question  = 0;             ///< the next question
    PhaseE                   m_phase     = PhaseE::SHOW;  ///< where the task stands
    PhaseE                   m_resume    = PhaseE::SHOW;  ///< where to go after feedback in a played game
    std::string              m_entry;                     ///< the number typed so far
    int                      m_mask      = 0;             ///< the grid's marks so far
    std::vector<int>         m_answers;                   ///< the answers given in this task
    std::vector<double>      m_seconds;                   ///< the time per answer
    double                   m_taskStart = 0.0;           ///< when the task began
    double                   m_askedAt   = 0.0;           ///< when the question was asked
    double                   m_shownAt   = 0.0;           ///< when the phase began
    bool                     m_lastRight = false;         ///< the last answer was right
    std::string              m_explain;                   ///< why
    int                      m_pile      = 0;             ///< tricks turned onto the pile
    bool                     m_revealed  = false;         ///< hidden parties have been shown
    std::vector<std::string> m_messages;                  ///< what the course said (test started, passed ...)
    std::vector<int>         m_autoAnswers;               ///< autoplay: the simulated learner's answers
    std::optional<doko::Game> m_game;                     ///< a played game
    double                   m_botAt     = 0.0;           ///< when the next bot plays
    std::optional<doko::TrickT> m_lastTrick;              ///< the trick just finished, shown a moment
    double                   m_lastUntil = 0.0;           ///< until when
    WidgetT                  m_widget;                    ///< the technique's widget
    double                   m_betScore  = 0.0;           ///< P4: the sum of the bets' scores
    int                      m_bets      = 0;             ///< P4: the bets made
    std::vector<int>         m_dailyAnswers;              ///< the game of the day: the two counts
    std::map<std::string, int> m_errorsBefore;            ///< the mistakes counted before the session (badge Fuchs)
    bool                     m_doppelkopf = false;        ///< a trick of 40 or more was counted right
    bool                     m_passed     = false;        ///< the stage test was passed in this session
    std::string              m_drill;                     ///< DRILL: the kind of mistake trained
    bool                     m_played     = false;        ///< a game was played in this session (it can be reviewed)
    std::vector<int>         m_results;                   ///< per task finished: 1 right, 0 not (the progress band)
    std::string              m_notice;                    ///< a short notice over the stage (harder, easier, the test)
    double                   m_noticeAt   = -1.0;         ///< when it came (-1: none)
    float                    m_scroll     = 0.0f;         ///< how far the answer panel's text is scrolled
    PhaseE                   m_scrolled   = PhaseE::SHOW; ///< the phase that scroll belongs to (reset on a change)
    int                      m_scrolledAt = -1;           ///< and the question (reset on a change)
    std::string              m_guide;                     ///< E5: the sentence on the last trick (empty: none)
    int                      m_guideTrick = -1;           ///< E5: the trick it is about
    double                   m_began      = 0.0;          ///< when the session began
    int                      m_talkSaid   = -1;           ///< A11: the step whose talk has sounded
    int                      m_talkReply  = -1;           ///< A11: the step whose question has been answered
    std::optional<trainer::PuzzleT> m_puzzle;             ///< PUZZLE: how far it is solved
    bool                     m_puzzleMissed = false;      ///< PUZZLE: the decision at hand was answered wrong before
};

/** One piece of the text column of a lesson's answer panel (Lesson.cpp). */
struct PieceT
{
    /** What the piece is. */
    enum class KindE
    {
        HEADING, ///< a small heading in capitals
        TEXT,    ///< a text broken into lines
        CHIP,    ///< a chip (the verdict, a sum)
        CHIPS,   ///< chips in a row, wrapping (m_text holds their texts, one a line)
        BARS,    ///< the bars of a rollout's outcomes
        TERMS    ///< the glossary's cards of the words above, as chips to tap (m_terms)
    };
    KindE            m_kind   = KindE::TEXT;    ///< what it is
    std::string      m_text;                    ///< its text
    float            m_size   = 20.0f;          ///< its text's height (a chip: its height)
    Color            m_colour = theme::Cream;   ///< its colour
    FontE            m_font   = FontE::TEXT;    ///< its font
    float            m_min    = 0.0f;           ///< TEXT: the smallest size it may shrink to (0: it keeps its size)
    ChipE            m_chip   = ChipE::NEUTRAL; ///< CHIP: its look
    IconE            m_icon   = IconE::NONE;    ///< CHIP: its icon
    std::vector<int> m_values;                  ///< BARS: the counts
    std::vector<std::string> m_terms;           ///< TERMS: the glossary's cards (trainer::glossary() ids)
    float            m_gap    = 10.0f;          ///< the space below it
};

/** The motion of the cards on the free game's table: only for the eye, it never holds up the game. */
struct MotionT
{
    int                       m_count = -1;      ///< the cards played when last looked (-1: not known, nothing moves)
    std::array<double, 4>     m_at{};            ///< when each card of the trick on the table was played
    std::array<Rectangle, 4>  m_from{};          ///< where each of them came from
    std::array<float, 4>      m_fromAlpha{};     ///< and how visible it was there
    double                    m_collectFrom = 0.0; ///< the finished trick glides to its winner from then
    double                    m_collectTo   = 0.0; ///< until then (0: it does not glide)
    std::vector<doko::Card>   m_handCards;       ///< the player's hand as drawn last
    std::vector<Rectangle>    m_handBoxes;       ///< and where its cards lay
    double                    m_swishAt = 0.0;   ///< the swish of the trick taken in sounds then (0: none to come)
    double                    m_chimeAt = 0.0;   ///< the chime of a special point won sounds then (0: none to come)
    /** The finished trick's special points the player may see: the slot (-1 for the whole trick) and the text key
     *  of the label. */
    std::vector<std::pair<int, std::string>> m_labels;
};

constexpr double BubbleTime = 1.6; ///< seconds a speech bubble stays, its fading included

/** A speech bubble at a seat of the free game's table: what the player there has just said. */
struct BubbleT
{
    int         m_seat  = 0;     ///< who says it, 0 to 3
    std::string m_text;          ///< the word ("Re!")
    double      m_at    = 0.0;   ///< when it pops up
    bool        m_heard = false; ///< its sound has been played
    std::string m_line;          ///< the voice line of the seat's character ("re", "no90" ...; empty: none)
};

/** What has been said at the free game's table, as far as the bubbles have shown it. */
struct SayT
{
    std::uint64_t        m_seed   = 0;     ///< the deal looked at
    int                  m_calls  = -1;    ///< the announcements seen of it (-1: no game looked at yet)
    bool                 m_swines = false; ///< the Schweine were in force when last looked
    bool                 m_hyper  = false; ///< likewise the Hyperschweine
    std::vector<BubbleT> m_bubbles;        ///< the bubbles shown or still to come
};

/** The free game (full rules: reservations, solos, all announcements, the score sheet, the tournament round). */
struct FreeT
{
    doko::Round                 m_round;           ///< the round: deal, game, moves, list (saved after each move)
    int                         m_step    = 0;     ///< 0 reservation, 1 playing, 2 result
    double                      m_botAt   = 0.0;   ///< when the next bot plays
    std::optional<doko::TrickT> m_last;            ///< the trick just finished
    double                      m_lastUntil = 0.0; ///< shown until
    std::vector<int>            m_askAfter;        ///< the tricks after which the counting question comes
    bool                        m_asking  = false; ///< the counting question is open
    bool                        m_askOwn  = false; ///< it asks for the own party (else the player's own tricks)
    int                         m_askValue = 0;    ///< the right answer
    std::string                 m_entry;           ///< the number typed
    std::optional<bool>         m_askRight;        ///< the answer given was right (shown until m_askUntil)
    double                      m_askUntil = 0.0;  ///< the answer's result is shown until
    int                         m_asked   = 0;     ///< counting questions in this game
    int                         m_askedRight = 0;  ///< of them right
    std::optional<doko::Card>   m_tip;             ///< the card the tip advises
    trainer::ExplainT           m_tipWhy;          ///< and why (the principle and the lead over the next card)
    double                      m_msPerSample = 0.0; ///< the strong bot's measured time per sample on this device
    bool                        m_roundEnded = false; ///< the tournament round's end is shown
    std::optional<doko::Round>  m_original;        ///< the round set aside while a practice position is played
    MotionT                     m_motion;          ///< the cards gliding over the table
    double                      m_dealAt   = -1.0; ///< when the deal shown began (-1: none shown, the hand lies open)
    double                      m_resultAt = -1.0; ///< when the result was first shown (the Augen bar fills from then)
    SayT                        m_say;             ///< the speech bubbles of the announcements
    std::vector<bool>           m_giving;          ///< Armut: the cards of takenHand() chosen to be returned
};

/** @brief A character's medallion: a disc in its colour with its emblem, as at the free game's table (Table.cpp).
 *  @param[in] c the middle
 *  @param[in] who the index into doko::character()
 *  @param[in] r the radius
 */
void drawCharacterMedal( Vector2 c, int who, float r );

/** @brief Draws a card turned about its middle, with a gold rim or a soft gold glow around it (Table.cpp).
 *  @param[in] ui the drawing
 *  @param[in] card the card
 *  @param[in] box where it lies before it is turned
 *  @param[in] degrees how far it is turned, clockwise
 *  @param[in] tint the card's tint (WHITE: as it is)
 *  @param[in] rim the gold rim's thickness, 0 for none
 *  @param[in] glow how strong the glow of a trick's winning card is, 0 for none
 */
void drawCardTurned( const Ui &ui, doko::Card card, Rectangle box, float degrees, Color tint, float rim, float glow );

/** @brief Draws a text broken into at most some lines (the last one cut with "…"), without the text scale (Home.cpp).
 *  @param[in] ui the shared parts
 *  @param[in] text the text
 *  @param[in] x the left edge
 *  @param[in] y the top
 *  @param[in] width the width
 *  @param[in] size the text's height
 *  @param[in] colour its colour
 *  @param[in] most the most lines
 *  @param[in] draw draw it (else only measure)
 *  @return the height used
 */
float drawLines( const Ui &ui, const std::string &text, float x, float y, float width, float size, Color colour,
                 int most, bool draw = true );

/** @brief A course's icon (Home.cpp).
 *  @param[in] course 'E', 'A', 'K', 'P', 'B', 'S' or 'T'
 *  @return the icon
 */
IconE courseIcon( char course );

/** @brief A day number as a date (Notebook.cpp).
 *  @param[in] day days since 1970
 *  @return "21.11."
 */
std::string dateOf( int day );

/** @brief Whether a question asks for a count of tricks (these get „Nachzählen“; Lesson.cpp).
 *  @param[in] q the question
 *  @return true for running totals
 */
bool countQuestion( const trainer::QuestionT &q );


struct HandEntryT; // the state of the screen „Blatt eingeben“, in HandEntry.cpp

/** The app. */
class App
{
public:
    /** @brief Loads the progress and opens the first screen.
     *  @param[in,out] ui the shared parts
     *  @param[in] options the command line
     */
    App( Ui &ui, const OptionsT &options );

    /** @brief One frame: input, logic, drawing.
     *  @return false when the app is to close
     */
    bool frame();

    /** @brief Whether another profile was chosen: the app is to be made anew (main.cpp).
     *  @return true then
     */
    bool restart() const { return m_restart; }

    /** @brief The progress, handed on when the profile changes.
     *  @return a copy
     */
    std::shared_ptr<const trainer::ProgressT> progress() const
    {
        return std::make_shared<const trainer::ProgressT>( m_progress );
    }

    /** @brief The autoplay is through all lessons it can play.
     *  @return true when done
     */
    bool autoplayDone() const { return m_autoDone; }

    /** @brief A recording (Record.cpp) has seen what it was asked to wait for.
     *  @return true when the recording may stop (see OptionsT::m_until)
     */
    bool recordDone() const;

    /** @brief Notes places worth a chapter mark (the result, the review) in the log of the recording; once a frame. */
    void recordNote();

    /** @brief The recording has reached the place it was asked to start at (OptionsT::m_from).
     *  @return true when frames are to be taken (always, without a place)
     */
    bool recordStarted() const;

    /** @brief The app's clock.
     *  @return the seconds of the last frame
     */
    double clock() const { return m_now; }

    /** @brief The folder for exported files: the documents on Windows and Linux, the app's folder on the shared
     *         storage on Android.
     *  @return the path without the last separator
     */
    static std::string exportFolder();

    /** @brief Sends the exports elsewhere (automatic runs: beside the profile, never into the user's documents).
     *  @param[in] folder the folder, empty for the usual one
     */
    static void setExportFolder( const std::string &folder );

private:
    /** @brief The autoplay runs as fast as it can (not while a video is recorded: that one keeps a human pace).
     *  @return true for a plain autoplay
     */
    bool fast() const { return m_options.m_autoplay && m_options.m_record.empty(); }

    /** @brief How long the autoplay waits before its next step.
     *  @param[in] quick the seconds of a plain autoplay
     *  @param[in] calm the seconds while a video is recorded
     *  @return the seconds
     */
    double pause( double quick, double calm ) const { return m_options.m_record.empty() ? quick : calm; }

    /** @brief Back: what Esc, the phone's back key, the gamepad's B, a right click and the round back buttons do. Out
     *         of a running free game or a session in progress, and quitting from the home areas, it asks first (the
     *         dialog of confirmDialog()); everything else goes back at once. */
    void goBack();

    /** @brief Opens a confirmation dialog (the clock stands and the screen takes no input while it is open).
     *  @param[in] kind what it asks
     */
    void openConfirm( ConfirmE kind );

    /** @brief Draws the open confirmation dialog over the dimmed screen and handles it: the main action (Enter, A)
     *         does what it asks, the other (Esc, B, a tap beside it) closes it. */
    void confirmDialog();

    /** @brief Whether the free game is running (dealt, not over, no practice position): leaving it asks first.
     *  @return true then
     */
    bool freeRunning() const;

    /** @brief Whether leaving the session loses something (a task begun: a step watched, an answer given, a game
     *         played; a probe or a game of the day under way): leaving it asks first.
     *  @return true then
     */
    bool sessionAtStake() const;

    /** @brief Where the screen stands for the gamepad's and the keys' focus (screen, area, page, phase): when it
     *         changes, the focus is placed anew.
     *  @return a text naming it
     */
    std::string focusContext() const;

    // Screens (App.cpp, Screens.cpp). Every screen draws on the canvas of 1.4: landscape on a wide window, portrait
    // otherwise (Ui::beginFrame( CanvasE::LANDSCAPE )), into the rectangles of its layout (Layout.h).
    /** @brief The title picture with the logo; a tap goes on to the course map (or, at the first start, the intro). */
    void title();
    /** @brief The first start: three pages with their dots (a picture, the title, the text), then the placement, the
     *         first lesson or, for who does not know Doppelkopf yet, the course Einstieg (the choice "beginner"). */
    void intro();
    /** @brief The home screen: the navigation (rail or bar) and the page of the area shown (Home.cpp). */
    void home();
    /** @brief Goes to an area of the home screen (its page from the top).
     *  @param[in] area the area
     */
    void goArea( AreaE area );
    /** @brief The keys that switch the area: L1 and R1 on the gamepad, Ctrl+1 to Ctrl+5 (on the home screen). */
    void areaKeys();
    /** @brief Draws the rail (landscape) or the bar (portrait) of the five areas; a tap goes there.
     *  @param[in] nav where it lies
     *  @param[in] wide the rail at the left (else the bar at the bottom)
     */
    void drawNav( RectT nav, bool wide );
    /** @brief The page „Lernen“: greeting, „Weiter lernen“, the free game, the small cards, the courses' tiles.
     *  @param[in] page its content box (scrolled)
     *  @param[in] wide the landscape canvas
     *  @return the height of the content
     */
    float learnPage( RectT page, bool wide );
    /** @brief The card „Weiter lernen“: the one recommendation with its ring and the main action, the day's goal at
     *         its foot.
     *  @param[in] box where
     *  @param[in] wide the landscape canvas
     *  @param[in] next the recommendation
     *  @param[in] goal the day's goal
     */
    void heroCard( Rectangle box, bool wide, const trainer::NextT &next, const trainer::DayGoalT &goal );
    /** @brief The height the card „Weiter lernen“ needs, its goal included.
     *  @param[in] width its width
     *  @param[in] wide the landscape canvas
     *  @param[in] next the recommendation
     *  @param[in] goal the day's goal
     *  @return the height
     */
    float heroHeight( float width, bool wide, const trainer::NextT &next, const trainer::DayGoalT &goal ) const;
    /** @brief The title and the line below of the recommendation.
     *  @param[in] next the recommendation
     *  @return the title and the line
     */
    std::pair<std::string, std::string> heroText( const trainer::NextT &next ) const;
    /** @brief The words of an item of the day's goal („2 Wiederholungen“, „1 neue Stufe“ …).
     *  @param[in] item the item
     *  @return the text
     */
    std::string goalText( const trainer::GoalItemT &item ) const;
    /** @brief The height the day's goal needs at the foot of „Weiter lernen“ (its items flow into lines).
     *  @param[in] goal the goal
     *  @param[in] width the room for it
     *  @param[in] wide the landscape canvas
     *  @return the height, 0 without items
     */
    float goalHeight( const trainer::DayGoalT &goal, float width, bool wide ) const;
    /** @brief Draws the day's goal: „HEUTE“, then the items with a mint tick when done; when all are done, the
     *         friendly line instead.
     *  @param[in] goal the goal
     *  @param[in] box where (the foot of the card, goalHeight() high)
     *  @param[in] wide the landscape canvas
     */
    void drawGoal( const trainer::DayGoalT &goal, Rectangle box, bool wide ) const;
    /** @brief Starts what „Weiter lernen“ recommends.
     *  @param[in] next the recommendation
     */
    void startNext( const trainer::NextT &next );
    /** @brief The card of the free game: the medallions of the three figures at the table, the level, the rating.
     *  @param[in] box where
     *  @param[in] wide the landscape canvas
     */
    void freeCard( Rectangle box, bool wide );
    /** @brief The page of a course's lessons (m_courseOpen): a row per lesson with its stages and its state.
     *  @param[in] page its content box (scrolled)
     *  @param[in] wide the landscape canvas
     *  @return the height of the content
     */
    float coursePage( RectT page, bool wide );
    /** @brief The page „Spielen“: the free game with its choices, the game of the day, „Meine Fehler“.
     *  @param[in] page its content box (scrolled)
     *  @param[in] wide the landscape canvas
     *  @return the height of the content
     */
    float playPage( RectT page, bool wide );
    /** @brief The page „Mehr“: the entries (Abendprotokoll, Blatt eingeben, Handbuch, Herkunft), „Nachschlagen“ with
     *         „Begriffe und Regeln“, the settings in four panels (Regeln, Ton und Musik, Anzeige, Fortschritt) and the
     *         panel „Dieses Gerät“.
     *  @param[in] page its content box (scrolled)
     *  @param[in] wide the landscape canvas
     *  @return the height of the content
     */
    float morePage( RectT page, bool wide );
    /** @brief The page „Begriffe und Regeln“ under „Mehr“ (Glossary.cpp): the glossary's cards in their groups, each
     *         with its first sentence; a tap opens the card.
     *  @param[in] page its content box (scrolled)
     *  @param[in] wide the landscape canvas
     *  @return the height of the content
     */
    float glossaryPage( RectT page, bool wide );
    /** @brief Draws the glossary's card m_glossaryCard over the dimmed screen and handles it (Glossary.cpp): the word,
     *         its text, the TSR's sections, the house rule with its state in the settings, the cards of the words it
     *         uses; „Schließen“, Esc, B or a tap beside it close it. The clock stands while it is open. */
    void glossaryCard();
    /** @brief The glossary's cards whose words a text uses (Glossary.cpp).
     *  @param[in] text the text
     *  @param[in] most the most cards
     *  @return their ids, in the order the words come
     */
    std::vector<std::string> termsIn( const std::string &text, int most = 4 );
    /** @brief The height the chips of glossary cards take in a width, wrapping (Glossary.cpp).
     *  @param[in] terms the cards' ids
     *  @param[in] width the room
     *  @param[in] height a chip's height
     *  @return the height
     */
    float termChipsHeight( const std::vector<std::string> &terms, float width, float height ) const;
    /** @brief Draws the chips of glossary cards in rows („? Dulle“); a tap opens the card (Glossary.cpp).
     *  @param[in] terms the cards' ids
     *  @param[in] x the left edge
     *  @param[in] y the top
     *  @param[in] width the room
     *  @param[in] height a chip's height
     */
    void termChips( const std::vector<std::string> &terms, float x, float y, float width, float height );
    /** @brief A page of text under „Mehr“ (the manual, the credits).
     *  @param[in] page its content box (scrolled)
     *  @param[in] prefix the text keys' prefix ("manual", "credits"): title, then paragraphs 1, 2 ...
     *  @return the height of the content
     */
    float textPage( RectT page, const std::string &prefix );
    /** @brief The page „Tempo messen“ under „Mehr“ (TempoView.cpp): what it does, the measurement with its ring (it
     *         runs on a thread of its own and can be stopped), the result as a list with a verdict per item.
     *  @param[in] page its content box (scrolled)
     *  @param[in] wide the landscape canvas
     *  @return the height of the content
     */
    float tempoPage( RectT page, bool wide );
    /** @brief The panel „Dieses Gerät“ of „Mehr“: the entry „Tempo messen“ and what the last measurement means.
     *  @param[in] box where
     *  @param[in] wide the landscape canvas
     */
    void devicePanel( Rectangle box, bool wide );
    /** @brief The height of the panel „Dieses Gerät“.
     *  @param[in] width its width
     *  @param[in] wide the landscape canvas
     *  @return the height
     */
    float devicePanelHeight( float width, bool wide ) const;
    /** @brief A saved choice of m_progress.m_choices as a number.
     *  @param[in] key the key
     *  @param[in] fallback the value when it is not there
     *  @return the value
     */
    int chosen( const char *key, int fallback ) const;
    /** @brief How the figures keep to the conventions (Mehr, Konventionen).
     *  @return the setting
     */
    doko::HabitsT habits() const;
    /** @brief A session's screen: the head with the progress band, the stage (cards, tricks, the hand, the table) and
     *         the answer panel (Lesson.cpp). */
    void session();
    /** @brief The result of a session: the score, the stage reached, what comes next (Lesson.cpp). */
    void result();
    /** @brief The page „Kladde“ (Notebook.cpp): the hit rate of every lesson as a tile in a row per course, the
     *         overview (the most common mistake, the probes, the real table), the charts of the estimates (B3) and of
     *         the games of the day, the twelve badges as medals with what earns them.
     *  @param[in] page its content box (scrolled)
     *  @param[in] wide the landscape canvas
     *  @return the height of the content
     */
    float kladdePage( RectT page, bool wide );
    /** @brief The page „Statistik“ (Notebook.cpp): the rating and the tournaments, the weekly counting curve, the
     *         error profile, the Bilanz gegen die Figuren and the games by rules and opponents; in landscape in two
     *         columns. Reviews one waiting game a frame for the error profile.
     *  @param[in] page its content box (scrolled)
     *  @param[in] wide the landscape canvas
     *  @return the height of the content
     */
    float statsPage( RectT page, bool wide );
    /** @brief The evening log (Screens.cpp): the entries at the left, the two fields with the number pad at the
     *         right; back to „Mehr“. */
    void logScreen();
    /** @brief Blatt eingeben: a hand from the real table tapped together, then judged (HandEntry.cpp); back to
     *         „Mehr“. */
    void handEntry();
    /** @brief The sample of the building blocks of 1.4: palette, fonts, buttons, panels, chips, progress, keys and the
     *         hint line (Bausteine.cpp). */
    void bausteine();
    /** @brief The free game: reservation, play, result (FreePlay.cpp). */
    void freePlay();
    /** @brief Opens the free game: continues the saved one, else deals. */
    void startFreeGame();
    /** @brief Deals the next free game of the round. */
    void dealFreeGame();
    /** @brief Sets the free game's step from the round (reservation, playing, result) and finishes a game that is
     *         over but not yet written down. */
    void freeResume();
    /** @brief Writes the round to its file (after each move, to continue later). */
    void saveRound() const;
    /** @brief The file of the round set aside during a practice position.
     *  @return the path next to the progress file
     */
    std::string originalPath() const;
    /** @brief Plays a reviewed game again from a costly card on, as a practice position that counts nowhere.
     *  @param[in] move the card to play again
     */
    void startPractice( const trainer::ReviewMoveT &move );
    /** @brief Ends a practice position: the round set aside comes back. */
    void endPractice();
    /** @brief Reviews the oldest counted free game that waits for the error profile and adds it. */
    void reviewQueued();
    /** @brief The file of the running round.
     *  @return the path next to the progress file
     */
    std::string roundPath() const;
    /** @brief Starts the free game after the reservation.
     *  @param[in] reserve what the player says
     *  @param[in] type the player's solo
     */
    void beginFreeGame( doko::ReserveE reserve, doko::GameTypeE type );

    /** @brief After the reservations or an answer to an Armut: the game begins, waits for the player, or is dealt
     *         again because nobody took the trumps. */
    void enterFreeGame();

    /** @brief The Armut in the panel of the reservation: whether to take the trumps, or which cards to return.
     *  @param[in] box the panel
     *  @param[in] wide the landscape canvas
     */
    void freePoverty( RectT box, bool wide );
    /** @brief The bot's or the autoplay's move in the free game, timed for the device. */
    void freeBotMove();
    /** @brief Draws and handles the counting question during the game: a glass panel with round number keys.
     *  @param[in] panel where the panel lies (the right column in landscape, over the hand in portrait)
     */
    void freeQuestion( RectT panel );
    /** @brief Writes the finished game onto the list and counts it. */
    void freeFinish();
    /** @brief The free game as text (the deal, the announcements, the tricks, the result).
     *  @return the text
     */
    std::string freeText() const;
    /** @brief The rules of a game in a short line ("Ohne Neunen · 2. Dulle sticht ...").
     *  @param[in] rules the rules
     *  @return the line
     */
    std::string rulesLine( const doko::RulesT &rules ) const;

    /** @brief How many of the cards returned in an Armut are trumps, in words ("ohne Trumpf", "1 Trumpf zurück").
     *  @param[in] g the game, an Armut
     *  @return the words
     */
    std::string trumpsBack( const doko::Game &g ) const;
    /** @brief The free game's table and the player's cards and announcements. */
    void freeTable();
    /** @brief Notes a card just played on the free game's table, so that it glides in (Table.cpp). */
    void freeMotion();
    /** @brief The free game's seats: the opponents' medallions, their cards left, whose turn it is (Table.cpp). */
    void freeSeats();
    /** @brief The free game's cards on the table, gliding in and, once taken, to the winner (Table.cpp).
     *  @param[in] showingLast the finished trick is still shown
     *  @param[in] layer 0 under the hand (a trick gliding to its winner), 1 over it (the rest)
     */
    void freeTrick( bool showingLast, int layer );
    /** @brief Looks for what has been said since the last frame (an announcement, a wedding, a solo, Schweine) and
     *         puts a speech bubble at the seat for each (FreePlay.cpp). */
    void freeSay();
    /** @brief The music cue the screen asks for ("menu", "lesson", the table's) and the audio's frame (App.cpp). */
    void musicFrame();
    /** @brief The music and voices after a free game: the stinger of a win or of a finished tournament and now and
     *         then an opponent's cheer or grumble (FreePlay.cpp). */
    void freeSounds();
    /** @brief Draws the speech bubbles at the seats and plays their sound; they fade by themselves and never hold up
     *         the game (Table.cpp). */
    void freeBubbles();
    /** @brief The Spickzettel on the free game's table, when it is on: a glass panel with the high trumps still out,
     *         the trumps and plain suits left and who has shown to be out of what (CribView.cpp). A game it was open
     *         in is marked for the statistics. Its switch is the tool „Zettel“ (freeTable()).
     *  @param[in] area where it may lie: its left edge, top and width, and the most height it may take
     *  @return the height it took (0 when it is off)
     */
    float freeCrib( RectT area );
    /** @brief Whether the Spickzettel is switched on (the choice "free.crib"; the autoplay screen "freeaids" too).
     *  @return true when it is shown on the table
     */
    bool cribOn() const;
    /** @brief The free game's result and score sheet. */
    void freeResult();
    /** @brief The reservation of the free game: who sits at the table, the hand, then gesund, a wedding or a solo. */
    void freeReserve();
    /** @brief The deal of the free game, shown: backs fly from the dealer to the seats, then the own hand turns
     *         open and fans out (Table.cpp). A tap ends it.
     *  @param[in] fan where the cards of the hand will lie
     *  @param[in] seats the four seats' medallions (seat 0: the middle of the hand)
     *  @return true while the deal is shown (the hand is then drawn by it)
     */
    bool freeDeal( const FanT &fan, const RectT *seats );
    /** @brief Draws the player's hand of the free game as a fan (Table.cpp): the cards that may be played bright,
     *         the others dimmed, the one under the mouse or the gamepad's cursor raised with a gold rim. A card is
     *         played by a click, by a finger's second tap (the first picks it: it rises whole, the fan opens round
     *         it), by dragging it up out of the fan (let go over the table), by its key (1 to 9, 0, Q, W choose it,
     *         the same key or Enter plays it) or by A; a long press shows it enlarged and plays nothing.
     *  @param[in] cards the hand
     *  @param[in] fan where its cards lie (fanLayout(), as many cards as the hand)
     *  @param[in] legal the cards that may be played now (empty: none to play, all bright)
     *  @param[in] raised per card of cards: raised (the tip's card)
     *  @param[in] game the game whose order the cards are sorted in (trumps first)
     *  @param[out] boxes where each card of cards lies (not turned), for the motion of a card played
     *  @param[in] any every card may be tapped (the marks of the technique „Umstecken“), not only those in legal
     *  @param[in] passive nothing may be tapped and nothing rises under the mouse (the review's position)
     *  @return the index into cards of the card tapped, -1 for none
     */
    int freeHand( const std::vector<doko::Card> &cards, const FanT &fan, const std::vector<doko::Card> &legal,
                  const std::vector<bool> &raised, const doko::Game &game, std::vector<Rectangle> *boxes,
                  bool any = false, bool passive = false );
    /** @brief Draws the card of the hand held by the pointer over the whole screen (dragged, or enlarged by a long
     *         press; Table.cpp), once a frame after the screen. */
    void drawLifted();
    /** @brief The head of the free game's screens: the round back button, the title and a line below it.
     *  @param[in] back where the back button lies
     *  @param[in] title where the title and the line lie
     *  @param[in] heading the title
     *  @param[in] big a large title in Fraunces (the result) instead of the small one in Barlow
     *  @param[in] line the line below the title
     *  @param[in] lineColour its colour
     *  @return true when the back button was tapped (the round is saved, the home screen comes)
     */
    bool freeHead( RectT back, RectT title, const std::string &heading, bool big, const std::string &line,
                   Color lineColour );
    /** @brief The tip and its reason as a glass panel (FreePlay.cpp), with chips for the words of the reason that the
     *         glossary explains.
     *  @param[in] area where it may lie: its left edge, top and width, and the most height it may take
     *  @return the height it took
     */
    float freeTipPanel( RectT area );
    /** @brief The hint line of the free game's screens (landscape, after a gamepad or the keyboard was used).
     *  @param[in] hint where it lies
     *  @param[in] cards the hand's cards may be chosen and played (L1/R1, A, their keys)
     *  @param[in] table the game runs: the tools' keys and buttons too (X/T, Y/S, View/Z, A, Start)
     */
    void freeHints( RectT hint, bool cards, bool table = false );
    /** @brief A seat's medallion: the character's disc with its emblem, or for the player a disc saying "Du"
     *         (Table.cpp).
     *  @param[in] c the middle
     *  @param[in] seat 0 to 3
     *  @param[in] radius the radius
     *  @param[in] glow how strong a golden glow around it is, 0 for none
     */
    void freeMedal( Vector2 c, int seat, float radius, float glow ) const;
    /** @brief The kind of the free game in words ("Normalspiel", "Solo von Greta: Herz-Solo").
     *  @return the text
     */
    std::string freeKind() const;
    /** @brief The review of a played game (Review.cpp): the waiting state while the strong bot reckons, then in
     *         landscape the list of the costly cards and the position of the one chosen side by side, in portrait the
     *         list and the position as pages. */
    void reviewScreen();
    /** @brief The list of the review's costly cards: a row each (the card played, the better one, the trick, the
     *         cost, the reason); a tap shows its position. It scrolls.
     *  @param[in] l the layout
     */
    void reviewList( const ReviewLayoutT &l );
    /** @brief The position of a costly card (the „Stelle“): the opponents' medallions with their parties as the player
     *         knew them, the trick, the hand as a fan with the better cards raised, the decision with its reason,
     *         „Stich zurück“ and „Stich weiter“ through the tricks before, and „Von hier neu spielen“.
     *  @param[in] l the layout
     *  @param[in] pick the costly card shown
     */
    void reviewStelle( const ReviewLayoutT &l, int pick );

    /** @brief The panel „Warum diese Karte?“: who played it, how it compares and the principle behind it.
     *  @param[in] box the panel
     *  @param[in] wide the landscape canvas
     */
    void reviewWhyPanel( Rectangle box, bool wide );
    /** @brief The name of a seat in the game reviewed: "Du", the character of its round, or the seat's place for a
     *         game of a lesson.
     *  @param[in] seat 0 to 3
     *  @return the name
     */
    std::string reviewSeatName( int seat ) const;
    /** @brief Opens the review of a game.
     *  @param[in] game the finished game
     *  @param[in] back the screen to return to
     *  @param[in] round the free round of the game, to play on from a card (nullptr for a lesson's game)
     */
    void openReview( const doko::Game &game, ScreenE back, const doko::Round *round = nullptr );
    /** @brief Starts the repetition of the due items. */
    void startRepeat();
    /** @brief Starts the training of one kind of mistake.
     *  @param[in] kind the error key
     */
    void startDrill( const std::string &kind );
    /** @brief Starts „Meine Fehler“: the due positions from the player's own games, each asked for its card. */
    void startMistakes();

    // The flow of a session (App.cpp).
    /** @brief Starts a session.
     *  @param[in] lesson the lesson
     */
    void startSession( const std::string &lesson );
    /** @brief Starts the probe. */
    void startProbe();
    /** @brief Starts the game of the day. */
    void startDaily();

    /** @brief Hands a text to others: Android's share menu, else the clipboard with a note.
     *  @param[in] text the text
     */
    void shareText( const std::string &text );

    /** @brief Shares a finished game as a code (trainer::shareCode()) with how it ended.
     *  @param[in] round the round
     */
    void shareGame( const doko::Round &round );

    /** @brief Deals a shared game; the running round is set aside until it is over.
     *  @param[in] game the shared game
     */
    void startShared( const trainer::SharedGameT &game );

    /** @brief The progress file of a profile.
     *  @param[in] id the profile
     *  @return its path
     */
    std::string profileFile( int id ) const;

    /** @brief The file of the profiles' list.
     *  @return its path
     */
    std::string profilesPath() const;

    /** @brief Writes the profiles' list. */
    void saveProfileList() const;

    /** @brief A profile's name to show („Ich“ for the first one as long as it has none).
     *  @param[in] id the profile
     *  @return the name
     */
    std::string profileName( int id ) const;

    /** @brief Opens the page „Profile“ and reads how far each is. */
    void openProfiles();

    /** @brief Saves and goes over to another profile (the app starts anew with it).
     *  @param[in] id the profile
     */
    void switchProfile( int id );

    /** @brief Deletes a profile with its files.
     *  @param[in] id the profile, not the one who plays
     */
    void deleteProfile( int id );

    /** @brief The page „Profile“ under „Mehr“.
     *  @param[in] page where
     *  @param[in] wide the landscape canvas
     *  @return its height
     */
    float profilesPage( RectT page, bool wide );

    /** @brief The page a profile's name is typed on. */
    void nameEntry();

    /** @brief Where the progress is exported to and imported from: the documents folder on Windows, the app's folder
     *         on the shared storage on Android; with the name in it for all profiles but the first.
     *  @return the path
     */
    std::string exportPath() const;

    /** @brief The page „Code eingeben“ (CodeEntry.cpp). */
    void codeEntry();

    /** @brief Reads the free round left in its file, and the one set aside for a practice position, unless they are
     *         there already. */
    void loadRound();

    /** @brief Starts the puzzle of the day (prepared in the background since the app's start). */
    void startPuzzle();

    /** @brief Prepares today's puzzle on a thread of its own, unless it is there already. */
    void preparePuzzle();

    /** @brief The card chosen in the puzzle: a right one is played and answered, a wrong one leaves the position. */
    void finishPuzzleMove();

    /** @brief The puzzle's result as a line to share.
     *  @return "DokoCount, Rätsel vom …"
     */
    std::string puzzleShare() const;
    /** @brief Starts the next task of the session. */
    void startTask();
    /** @brief Moves on after a step was shown or a question answered. */
    void advance();
    /** @brief Records an answer.
     *  @param[in] value the number, the choice or the grid mask
     */
    void answer( int value );
    /** @brief Finishes the task: scores it, steers the course, saves. */
    void finishTask();
    /** @brief Whether the current step waits to be turned (a trick of a running total).
     *  @return true for tricks that are counted one by one
     */
    bool turnableStep() const;
    /** @brief Checks and awards badges after a session.
     *  @param[in] points the session's points
     */
    void checkBadges( int points );
    /** @brief Awards a badge once.
     *  @param[in] key the badge
     */
    void award( const std::string &key );

    // A session's screen in the look of 1.4 (Lesson.cpp).
    /** @brief The rectangles of the session's screen for this frame: in portrait the stage grows over most of the
     *         panel while the player plays or recounts (the panel then holds only a few lines).
     *  @return the layout
     */
    LessonLayoutT sessionLayout() const;
    /** @brief The head of a session's screens: the round back button, the title and its line, the progress band and
     *         „Aufgabe n von m“ with the test's chip.
     *  @param[in] l the layout
     *  @param[in] band draw the progress band (not on the result)
     *  @return true when the back button was tapped (the home screen comes)
     */
    bool lessonHead( const LessonLayoutT &l, bool band );
    /** @brief The line under the session's title: the lesson's description, or what the session is.
     *  @return the text
     */
    std::string sessionLine() const;
    /** @brief The hint line of a session's screens (landscape, after a gamepad or the keyboard was used): what works
     *         on the screen now, in the language of the input used last.
     *  @param[in] l the layout
     *  @param[in] digits the number pad is open (digits, Enter)
     *  @param[in] cards the hand's cards may be chosen and played (L1/R1)
     */
    void lessonHints( const LessonLayoutT &l, bool digits, bool cards );
    /** @brief The choice typed this frame: the keys 1 to 9 for the first to ninth choice.
     *  @param[in] count the choices there are
     *  @return the choice, 0 for the first; -1 when none was typed
     */
    int typedChoice( int count ) const;
    /** @brief The intro of a session: the technique, or the principle of the stage (Spielführung), in a wide panel
     *         with the main action „Los geht's“.
     *  @param[in] l the layout
     *  @param[in] autoNow the autoplay acts now
     */
    void lessonIntro( const LessonLayoutT &l, bool autoNow );
    /** @brief Draws the current step on the stage: cards in a row, a trick around the seats (with the own hand and the
     *         pile), the hand as a fan, a situation with its table view; while a question with cards to choose is
     *         open, those cards (to tap); the aids at the foot.
     *  @param[in] l the layout
     *  @return the index of a card tapped among those to choose, PlayerCount for a tap on the trick, -1 for none
     */
    int drawStage( const LessonLayoutT &l );
    /** @brief A trick around the seats on the stage, with the seats' names (and their parties when shown).
     *  @param[in] area where the trick lies
     *  @param[in] cards the cards in playing order
     *  @param[in] leader the seat that led
     *  @param[in] count the cards to draw
     *  @param[in] winner the seat that took it (-1 none): its card glows
     *  @param[in] counted the trick goes to the counted side (the glow is gold, else soft)
     *  @param[in] parties each seat's party to show (-1: none), or nullptr for names only
     *  @param[in] turn the seat whose turn it is (its name gold), -1 for none
     *  @param[in] you draw the name of seat 0 (not while the player's hand lies below)
     */
    void stageTrick( RectT area, const std::vector<doko::Card> &cards, int leader, int count, int winner, bool counted,
                     const int *parties, int turn, bool you );
    /** @brief Cards to mark on the stage (the big six, Füchse and Karlchen): in rows, a tap marks one (gold rim and
     *         check); after the answer the cards that are out have a mint rim, a wrong mark an amber one.
     *  @param[in] area where they lie
     *  @param[in] q the question; its choices are the cards
     */
    void stageGrid( RectT area, const trainer::QuestionT &q );
    /** @brief A seat's name as a small glass tag, with its party in its colour.
     *  @param[in] at the anchor (see align) at the tag's top
     *  @param[in] align how at is meant
     *  @param[in] seat 0 to 3
     *  @param[in] party the party to show (0 Re, 1 Kontra), -1 for none
     *  @param[in] gold the tag is gold (the counted side, whose turn it is)
     */
    void seatTag( Vector2 at, AlignE align, int seat, int party, bool gold );
    /** @brief Draws a row of chips at the top of an area and takes their height off it.
     *  @param[in,out] area the area; afterwards what is below the row
     *  @param[in] chips the chips' texts and looks
     */
    void stageChips( RectT &area, const std::vector<std::pair<std::string, ChipE>> &chips );
    /** @brief K9: under the hand, what has run of the suit asked about and who has shown to be out of what.
     *  @param[in] step the hand step; its m_args say what to show
     *  @param[in] area where it may lie
     */
    void drawRunFacts( const trainer::StepT &step, RectT area );
    /** @brief Spielführung (PlayView.cpp): over the cards to choose from, the other seats as three glass panels with
     *         their party, what they have announced and shown to be out of, their card in the running trick and their
     *         open hands; below them the cards still out, whose is unknown.
     *  @param[in] step the situation step; its m_view says what to show
     *  @param[in] area where it may lie (its top, left and width)
     *  @return the height it took (0 when there is no view)
     */
    float drawPlayView( const trainer::StepT &step, RectT area );
    /** @brief The column of texts of the answer panel: drawn top-down in its area; pieces with a smallest size shrink
     *         when all would not fit, and when they still do not fit the column scrolls.
     *  @param[in] area where the column lies
     *  @param[in] pieces the pieces, top-down
     *  @return the height it took
     */
    float drawColumn( RectT area, std::vector<PieceT> pieces );
    /** @brief The height of a piece of the column at a text height.
     *  @param[in] piece the piece
     *  @param[in] width the column's width
     *  @param[in] size its text's height
     *  @return the height with the gap below it
     */
    float pieceHeight( const PieceT &piece, float width, float size ) const;
    /** @brief The answer panel while a step is shown: what happens, what will be asked, the technique's widget and
     *         the step's action.
     *  @param[in] panel the panel's box
     *  @param[in] turn the step is a trick to turn
     *  @return true when the action was tapped
     */
    bool panelShow( RectT panel, bool turn );
    /** @brief The answer panel while a question is open: the question, then the number pad, the choices as tiles, the
     *         seats to mark, or the hint to tap the cards on the stage; the main action „Prüfen“. Answers through
     *         answer().
     *  @param[in] panel the panel's box
     *  @param[in] chosen the card tapped on the stage this frame (-1 for none)
     */
    void panelAsk( RectT panel, int chosen );
    /** @brief The answer panel after an answer: the verdict as a mint or amber chip, the right answer, the
     *         explanation, the sums of the probe on 240, a rollout's outcomes; „Nachzählen“ and „Weiter“.
     *  @param[in] panel the panel's box
     *  @param[out] recount „Nachzählen“ was tapped
     *  @return true when „Weiter“ was tapped
     */
    bool panelFeedback( RectT panel, bool &recount );
    /** @brief The words of the situation shown, when it has cards (they stand in the answer panel then).
     *  @return the text, empty for another step or a situation in words only (on the stage)
     */
    std::string situationText() const;
    /** @brief What the panel says while tricks are shown and nothing is asked yet: what to count or to watch.
     *  @return the text
     */
    std::string watchText() const;

    /** @brief A11, „Am lauten Tisch“: what is said while the current step is shown.
     *  @return the talk, or nullptr when nobody speaks
     */
    const trainer::TalkT *talkNow() const;

    /** @brief A11: whether somebody waits for a reply; the trick is not turned before.
     *  @return true while the question is open
     */
    bool talkPending() const;

    /** @brief A11: draws the speaker with his words in a bubble and lets the voice sound once.
     *  @param[in] strip where on the stage, above the trick
     */
    void drawTalk( RectT strip );
    /** @brief One frame of a played game: bots, the player's card, announcements, questions at their tricks; the
     *         table on the stage, the game's state and the announcement in the panel.
     *  @param[in] l the layout
     *  @param[in] autoNow the autoplay acts now
     */
    void playFrame( const LessonLayoutT &l, bool autoNow );
    /** @brief "Nachzählen": the tricks of the task with their values and the running total on the stage.
     *  @param[in] l the layout
     */
    void drawRecount( const LessonLayoutT &l );

    // The memory techniques' widgets (Widgets.cpp).
    /** @brief Prepares the widget of a new task. */
    void widgetStart();
    /** @brief Updates the widget when a trick has been shown or turned.
     *  @param[in] step the trick's step
     */
    void widgetTrick( const trainer::StepT &step );
    /** @brief Whether the technique's widget shows now (in the answer panel, while the tricks are shown).
     *  @return true then
     */
    bool widgetShown() const;
    /** @brief The height the widget takes.
     *  @param[in] width the width it has
     *  @return the height (0 when it does not show)
     */
    float widgetHeight( float width ) const;
    /** @brief Draws and handles the widget.
     *  @param[in] area where it lies (its height: widgetHeight())
     */
    void drawWidget( RectT area );

    // Texts.
    /** @brief A value for a text: keys of names ("party.0", "seat.2", "card.HT", "e.order") become their names,
     *         "the.HT" the card with its article („die Herz-Zehn“), "acc.CJ" as an object („den Kreuz-Buben“).
     *  @param[in] arg the value
     *  @return the text
     */
    std::string argText( const std::string &arg ) const;
    /** @brief The question's text with its values.
     *  @param[in] q the question
     *  @return the text
     */
    std::string promptText( const trainer::QuestionT &q ) const;
    /** @brief A card's German name ("Kreuz-Dame").
     *  @param[in] card the card
     *  @return the name
     */
    std::string cardName( doko::Card card ) const;
    /** @brief An explanation's short line: the principle with its cards, chance and suit filled in, as tipLine()
     *         does for the tip (FreePlay.cpp).
     *  @param[in] why the explanation (trainer::explainChoice, trainer::explainMistake)
     *  @return the text
     */
    std::string whyLine( const trainer::ExplainT &why ) const;
    /** @brief The line under a costly card of the review: why the better card was better, else the kind of mistake
     *         read from the trick, else nothing (FreePlay.cpp).
     *  @param[in] move the costly card
     *  @return the text, empty when there is nothing to say
     */
    std::string reviewReason( const trainer::ReviewMoveT &move ) const;
    /** @brief The title of the running session: the lesson, or the kind of session.
     *  @return the text
     */
    std::string sessionTitle() const;
    /** @brief Why the free game's tip advises its card, in one short line (FreePlay.cpp).
     *  @return the text
     */
    std::string tipLine() const;
    /** @brief How much the tip's card brings more than the second best, in game points (FreePlay.cpp).
     *  @return the text
     */
    std::string tipLead() const;
    /** @brief The name of a seat in the free game: "Du", or the character sitting there.
     *  @param[in] seat 0 to 3
     *  @return the name
     */
    std::string seatName( int seat ) const;
    /** @brief The answer as the player would read it (a number, a card, a range, the marked cards).
     *  @param[in] q the question
     *  @param[in] value the answer
     *  @return the text
     */
    std::string answerText( const trainer::QuestionT &q, int value ) const;
    /** @brief The status line of a lesson on the course map.
     *  @param[in] id the lesson
     *  @return the text
     */
    std::string status( const std::string &id ) const;
    /** @brief The place of the story the player has reached (PLAN 5): 0 kitchen table to 3 tournament.
     *  @return the place
     */
    int place() const;

    /** @brief Saves the progress. */
    void save();
    /** @brief Today's day number.
     *  @return days since 1970
     */
    static int today();

    Ui                 &m_ui;              ///< the shared parts
    OptionsT            m_options;         ///< the command line
    std::string         m_path;            ///< the progress file
    std::string         m_base;            ///< the first profile's progress file; the others lie in folders beside it
    trainer::ProfilesT  m_profiles;        ///< the profiles of this device
    std::map<int, std::string> m_profileLines; ///< „Profile“: how far each is, by its id
    int                 m_profileAsk = -1; ///< the profile the question to delete is about
    int                 m_nameOf     = -1; ///< the profile whose name is typed, -1 for a new one
    std::string         m_name;            ///< the name so far
    bool                m_restart    = false; ///< another profile was chosen
    trainer::ProgressT  m_progress;        ///< the player's progress
    trainer::Course     m_course;          ///< the course on it
    ScreenE             m_screen = ScreenE::HOME; ///< the screen shown
    AreaE               m_area   = AreaE::LEARN; ///< the home screen's area (Kladde and Statistik return to it)
    char                m_courseOpen = 0;  ///< the course whose lessons the area „Lernen“ lists (0: none)
    MorePageE           m_morePage = MorePageE::MAIN; ///< the page of the area „Mehr“
    std::unique_ptr<trainer::TempoRun> m_tempoRun; ///< „Tempo messen“ while it runs (or has just run)
    bool                m_tempoStopped = false; ///< „Tempo messen“ was stopped before its end (said on the page)
    double              m_tempoShownAt = -1.0; ///< when the last result was kept (--screen tempo ends then)
    float               m_pageScroll = 0.0f; ///< how far the page of the home screen is scrolled
    float               m_pageHeight = 0.0f; ///< the height of that page's content (last frame)
    Texture2D           m_appIcon = {};    ///< the app's icon at the top of the rail, loaded when first shown
    int                 m_badgeShown = -1; ///< the badge of the Kladde whose text shows (-1: none)
    int                 m_introPage = 0;   ///< the page of the first start
    ScreenE             m_afterTitle = ScreenE::HOME; ///< where the title picture leads
    Texture2D           m_titleArt = {};   ///< the title picture, loaded while the title screen is shown
    Texture2D           m_titleLogo = {};  ///< the logo over it
    SessionT            m_session;         ///< the session running
    std::future<trainer::PuzzleT> m_puzzleJob;     ///< today's puzzle while it is being made (its thread is detached)
    int                           m_puzzleDay = -1; ///< the day it is made for
    std::uint64_t       m_seed   = 1;      ///< the next task's seed
    double              m_now    = 0.0;    ///< the time of this frame
    float               m_logScroll = 0.0f; ///< how far the evening log's entries are scrolled
    float               m_logHeight = 0.0f; ///< the height of the entries (last frame)
    std::string         m_logOwn;          ///< the evening log: the count being typed
    std::string         m_logActual;       ///< the evening log: the result being typed
    bool                m_logActualField = false; ///< the evening log: typing into the result
    std::shared_ptr<HandEntryT> m_handEntry; ///< Blatt eingeben: the hand tapped in and its judging (HandEntry.cpp)
    FreeT               m_free;            ///< the free game
    std::string         m_tableCue = "table"; ///< the music of the free game's table ("table" or "table_2", changes per game)
    int                 m_cheerSeat = -1;  ///< the opponent who last cheered or grumbled after a game (-1: none)
    std::optional<doko::Game> m_reviewGame; ///< the game being reviewed
    ScreenE                   m_statsBack = ScreenE::HOME; ///< FREE: the statistics were opened from a game's result
    std::optional<trainer::GameReviewT> m_review; ///< its review, once computed
    ScreenE             m_reviewBack = ScreenE::HOME; ///< where the review returns to
    std::optional<doko::Round> m_reviewRound; ///< the free round of the game reviewed (to play on from a card)
    std::string         m_reviewQueued;    ///< that game as queued for the error profile (taken out once reviewed)
    int                 m_reviewPick  = -1; ///< the costly card looked at, -1 for the list
    int                 m_reviewTrick = 0; ///< the place shown with it: a trick before it, the decision, a trick after
    std::string         m_code;             ///< „Code eingeben“: the signs so far
    int                 m_reviewWhy   = -1; ///< the card of another player asked about (cards before it), -1 for none
    std::optional<trainer::PlayedT> m_reviewPlayed; ///< why it was played, once reckoned
    float               m_reviewScroll = 0.0f; ///< how far the review's list is scrolled
    float               m_reviewHeight = 0.0f; ///< the height of the list (last frame)
    std::optional<doko::Game> m_lastPlayed; ///< the last game played in a lesson (to review it)
    std::string         m_toast;           ///< a short message over the screen
    double              m_toastUntil = 0.0; ///< until when
    trainer::SimLearner m_auto;            ///< autoplay: the simulated learner
    double              m_autoAt = 0.0;    ///< autoplay: when to act next
    bool                m_autoDone = false; ///< autoplay: nothing left to play
    bool                m_quit   = false;  ///< close the app
    ConfirmE            m_confirm = ConfirmE::NONE; ///< the confirmation dialog open over the screen
    std::string         m_glossaryCard;    ///< the glossary's card open over the screen (empty: none; Glossary.cpp)
    bool                m_glossaryFresh = false; ///< the card opened this frame (the release that opened it is no tap)
    trainer::TermWordsT m_termWords;       ///< the glossary's words, read from the texts when first needed
    bool                m_termOpened = false; ///< --screen holdterm: the first card of an explanation was opened
    int                 m_confirmCall = 0; ///< CALL: the announcement asked about (doko::CallE)
    bool                m_confirmFresh = false; ///< the dialog opened this frame (the release that opened it is no tap)
    double              m_pausedFor = 0.0; ///< the seconds the clock stood while a dialog was open
    double              m_rawLast = -1.0;  ///< the clock before the pauses, last frame
    std::string         m_focusContext;    ///< where the screen stood for the focus (a change places it anew)
    std::optional<doko::Card> m_grab;      ///< the card of the hand held by the pointer (dragged up to play it)
    std::optional<doko::Card> m_picked;    ///< the card of the hand picked by a first tap (a second one plays it)
    std::optional<doko::Card> m_lifted;    ///< a card drawn over the screen this frame (dragged, or a long press)
    Rectangle           m_liftedBox = {};  ///< and where

    // Motion around the screens (App.cpp): the fade between screens, the answer's flash, the celebration.
    /** @brief Fades a new screen in from the bare felt (short, and not in the autoplay). */
    void drawTransition();
    /** @brief The tapped answer glows a moment: soft green when right, amber when not. */
    void drawFlash();
    /** @brief A passed stage: a few card suits fall while the result glows gold, at most 1.5 s; a tap ends it. */
    void drawCelebration();

    ScreenE             m_shownScreen = ScreenE::HOME; ///< the screen drawn last frame
    double              m_changedAt   = -1.0;          ///< when the screen changed
    Rectangle           m_flashBox    = {};            ///< the answer tapped
    double              m_flashAt     = -1.0;          ///< when (-1: no flash)
    bool                m_flashRight  = false;         ///< it was right
    double              m_celebrateAt = -1.0;          ///< when the celebration began (-1: none)
};

} // namespace app
