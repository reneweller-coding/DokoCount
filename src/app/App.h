/** @file App.h
 *  @brief The screens of the trainer: the course map, a lesson's session, its result, the settings.
 *  @author DokoCount
 */
#pragma once

#include "app/Ui.h"

#include "trainer_core/Course.h"
#include "trainer_core/Learner.h"

#include <string>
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
    std::string m_lesson;           ///< start straight in this lesson
    int         m_width    = 540;   ///< the window's width on Windows
    int         m_height   = 960;   ///< the window's height on Windows
};

/** The screens. */
enum class ScreenE
{
    HOME,     ///< the course map
    SETTINGS, ///< the settings
    SESSION,  ///< a lesson's tasks
    RESULT    ///< a session's result
};

/** Where a task stands. */
enum class PhaseE
{
    SHOW,     ///< a step is shown; a trick waits to be turned
    ASK,      ///< a question waits for its answer
    FEEDBACK  ///< right or wrong is shown
};

/** One session: a row of tasks of one lesson. */
struct SessionT
{
    std::string              m_lesson;              ///< the lesson
    int                      m_total    = 0;        ///< tasks in the session
    int                      m_done     = 0;        ///< tasks finished
    int                      m_right    = 0;        ///< of them right
    trainer::TaskT           m_task;                ///< the task running
    int                      m_step     = 0;        ///< the step shown
    int                      m_question = 0;        ///< the next question
    PhaseE                   m_phase    = PhaseE::SHOW; ///< where the task stands
    std::string              m_entry;               ///< the number typed so far
    std::vector<int>         m_answers;             ///< the answers given in this task
    std::vector<double>      m_seconds;             ///< the time per answer
    double                   m_taskStart = 0.0;     ///< when the task began
    double                   m_askedAt   = 0.0;     ///< when the question was asked
    double                   m_shownAt   = 0.0;     ///< when the phase began
    bool                     m_lastRight = false;   ///< the last answer was right
    std::string              m_explain;             ///< what was wrong
    int                      m_pile      = 0;       ///< tricks turned onto the pile
    std::vector<std::string> m_messages;            ///< what the course said (test started, passed ...)
    std::vector<int>         m_autoAnswers;         ///< autoplay: the simulated learner's answers
};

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

    /** @brief The autoplay is through all lessons it can play.
     *  @return true when done
     */
    bool autoplayDone() const { return m_autoDone; }

private:
    /** @brief The course map. */
    void home();

    /** @brief The settings screen. */
    void settings();

    /** @brief A session's screen. */
    void session();

    /** @brief The result of a session. */
    void result();

    /** @brief Starts a session.
     *  @param[in] lesson the lesson
     */
    void startSession( const std::string &lesson );

    /** @brief Starts the next task of the session. */
    void startTask();

    /** @brief Moves on after a step was shown or a question answered. */
    void advance();

    /** @brief Records an answer.
     *  @param[in] value the number or the choice
     */
    void answer( int value );

    /** @brief Finishes the task: scores it, steers the course, saves. */
    void finishTask();

    /** @brief Whether the steps of the running task are turned one by one (a running total).
     *  @return true for sums over tricks
     */
    bool sequenceStep() const;

    /** @brief Draws the table with the current step.
     *  @param[in] tapToTurn the trick can be tapped to turn it
     *  @return true when the trick was tapped
     */
    bool drawTable( bool tapToTurn );

    /** @brief Draws and handles the input of the current question: the number pad, choice buttons, or the cards on
     *         the table as choices. */
    void drawInput();

    /** @brief The cards of a step laid out on the table.
     *  @param[in] count how many
     *  @return their boxes
     */
    std::vector<Rectangle> cardBoxes( int count ) const;

    /** @brief The answer as the player would read it (a number, a card, a range).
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

    /** @brief Saves the progress. */
    void save() const;

    /** @brief Today's day number.
     *  @return days since 1970
     */
    static int today();

    Ui                &m_ui;              ///< the shared parts
    OptionsT           m_options;         ///< the command line
    std::string        m_path;            ///< the progress file
    trainer::ProgressT m_progress;        ///< the player's progress
    trainer::Course    m_course;          ///< the course on it
    ScreenE            m_screen = ScreenE::HOME; ///< the screen shown
    SessionT           m_session;         ///< the session running
    std::uint64_t      m_seed   = 1;      ///< the next task's seed
    double             m_now    = 0.0;    ///< the time of this frame
    trainer::SimLearner m_auto;           ///< autoplay: the simulated learner
    double             m_autoAt = 0.0;    ///< autoplay: when to act next
    bool               m_autoDone = false; ///< autoplay: nothing left to play
    bool               m_quit   = false;  ///< close the app
};

} // namespace app
