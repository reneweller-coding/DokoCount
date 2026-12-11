/** @file Record.h
 *  @brief Recording a video: every frame of a hidden window as a numbered picture, on a fixed time step.
 *
 *  `--record <folder> --seconds N --fps 30 --size 1920x1080` turns the autoplay into a camera: the app's clock
 *  advances exactly 1 / fps a frame (not the wall clock), so the pace of the screens is that of a calm player and
 *  does not depend on how fast the machine renders. The frames go to `<folder>/frame_000001.png` and so on; the
 *  sound is not played (an automatic run is muted): the decisions of the audio (cues, stingers, voices, effects)
 *  stand with their time in `<folder>/events.log`, from which tools/video/make_video.py mixes the track.
 *
 *  @author DokoCount
 */
#pragma once

#include "app/App.h"

#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace app
{

/** Writes the frames (the pictures are packed on a few threads, the render loop only reads the pixels). */
class Recorder
{
public:
    /** @brief Does nothing until start() is called. */
    Recorder() = default;

    /** @brief A recorder owns its writer threads and is not copied.
     *  @param[in] other the recorder
     */
    Recorder( const Recorder &other ) = delete;

    /** @brief A recorder owns its writer threads and is not copied.
     *  @param[in] other the recorder
     *  @return this recorder
     */
    Recorder &operator=( const Recorder &other ) = delete;

    /** @brief Finishes the writing. */
    ~Recorder();

    /** @brief Opens the folder, sends stderr to its events.log and starts the writers.
     *  @param[in] options the command line (OptionsT::m_record, m_fps, m_seconds)
     *  @return false when no recording is asked for or the folder cannot be made
     */
    bool start( const OptionsT &options );

    /** @brief Whether frames are being recorded.
     *  @return true after a successful start()
     */
    bool active() const { return m_active; }

    /** @brief Takes the frame just drawn (call before EndDrawing()).
     *  @param[in] now the app's clock, noted in the log with the first frame
     *  @return the number of frames taken so far
     */
    int capture( double now );

    /** @brief The frames taken so far.
     *  @return their number
     */
    int taken() const { return m_frames; }

    /** @brief The most frames the recording takes (OptionsT::m_seconds times m_fps).
     *  @return the number of frames
     */
    int limit() const { return m_limit; }

    /** @brief Waits for the writers and closes the log. */
    void finish();

private:
    /** One frame on its way to a file. */
    struct JobT
    {
        std::string    m_path;   ///< the file
        unsigned char *m_pixels; ///< RGBA, owned by the job until it is written
        int            m_width;  ///< the picture's width
        int            m_height; ///< the picture's height
    };

    /** @brief The writers' loop: takes frames from the queue until it is closed. */
    void work();

    bool                     m_active = false; ///< recording
    bool                     m_closing = false; ///< no more frames come
    int                      m_frames = 0;     ///< frames taken
    int                      m_limit  = 0;     ///< frames at most
    std::string              m_dir;            ///< the folder
    std::mutex               m_lock;           ///< guards the queue
    std::condition_variable  m_more;           ///< a frame is waiting or the queue closes
    std::condition_variable  m_room;           ///< the queue has room again
    std::deque<JobT>         m_queue;          ///< frames waiting to be written
    std::vector<std::thread> m_threads;        ///< the writers
};

} // namespace app
