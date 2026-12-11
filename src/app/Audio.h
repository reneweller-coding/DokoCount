/** @file Audio.h
 *  @brief Music and voices: the cues of the loops (menu, table, lesson) with their crossfade, the stingers, and the
 *         lines the characters say (docs/AUDIO.md).
 *
 *  Without a sound device (--mute) the same decisions are made and logged, only nothing is loaded or played, so
 *  that automatic runs can check which cue or voice would sound when. The levels of the effects stay with Ui.
 *
 *  @author DokoCount
 */
#pragma once

#include "raylib.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace app
{

/** Plays the music (streams) and the voices (short sounds, loaded when first needed). */
class Audio
{
public:
    static constexpr int   MusicLevels = 4;    ///< off, quiet, middle, loud
    static constexpr float FadeTime    = 1.0f; ///< seconds of a crossfade between two cues

    /** @brief Starts it; the sound device must be open already when @p device is true.
     *  @param[in] device the sound device is open (else everything is only decided and logged)
     *  @param[in] log write every cue, sting and voice to stderr
     *  @param[in] watchFocus pause the music while the window has lost the focus
     */
    void open( bool device, bool log, bool watchFocus );

    /** @brief Stops everything and frees what was loaded. */
    void close();

    /** @brief Sets the music's loudness.
     *  @param[in] level 0 (off) to MusicLevels - 1
     */
    void setMusicLevel( int level );

    /** @brief The music's loudness.
     *  @return 0 (off) to MusicLevels - 1
     */
    int musicLevel() const { return m_musicLevel; }

    /** @brief Switches the characters' voices on or off.
     *  @param[in] on true for on
     */
    void setVoices( bool on ) { m_voices = on; }

    /** @brief Whether the voices are on.
     *  @return true when they are
     */
    bool voices() const { return m_voices; }

    /** @brief One frame: sets the cue (a change fades over), moves the fades, feeds the streams, says what is due.
     *  @param[in] now the time in seconds (the app's clock)
     *  @param[in] cue "menu", "table", "table_2" or "lesson" (empty: silence)
     */
    void frame( double now, const std::string &cue );

    /** @brief Plays a stinger once; the loop is ducked meanwhile (not at all when the music is off).
     *  @param[in] name "win" or "tournament"
     *  @return how long it lasts in seconds (0 when it does not sound)
     */
    double sting( const std::string &name );

    /** @brief Says a line of a character, unless another voice is still sounding.
     *  @param[in] who the character's id ("greta")
     *  @param[in] line "re", "kontra", "no90", "no60", "no30", "black", "wedding", "solo", "pigs", "cheer", "grumble"
     *  @return true when it was played (or would be, without a device)
     */
    bool voice( const std::string &who, const std::string &line );

    /** @brief Says a line a little later (one at a time; a second request replaces the first).
     *  @param[in] delay seconds from now
     *  @param[in] who the character's id
     *  @param[in] line the line
     */
    void voiceLater( double delay, const std::string &who, const std::string &line );

    /** @brief A random number.
     *  @param[in] n the range
     *  @return 0 to n - 1
     */
    int roll( int n );

    /** @brief The time of the last frame.
     *  @return the seconds on the app's clock
     */
    double now() const { return m_now; }

    /** @brief The cue now playing.
     *  @return its name (empty: none)
     */
    const std::string &cue() const { return m_cue; }

private:
    /** One stream of a cue, fading in or out. */
    struct SlotT
    {
        Music m     = {};   ///< the stream
        bool  real  = false; ///< it was loaded (a device is open)
        float gain  = 0.0f; ///< how far it has faded in, 0 to 1
        float aim   = 1.0f; ///< where it fades to
    };

    /** @brief A stinger or a voice sound, loaded when first asked for.
     *  @param[in] path the file under the assets
     *  @return the sound (frameCount 0 when it is missing)
     */
    Sound &sound( const std::string &path );

    /** @brief The seconds a sound lasts.
     *  @param[in] s the sound
     *  @param[in] fallback what to give without a device
     *  @return the seconds
     */
    double lengthOf( const Sound &s, double fallback ) const;

    bool                    m_device     = false; ///< the sound device is open
    bool                    m_log        = false; ///< decisions go to stderr
    bool                    m_watchFocus = false; ///< pause when the window loses the focus
    bool                    m_paused     = false; ///< the streams are paused for that
    int                     m_musicLevel = 1;     ///< the loudness, 0 for off
    bool                    m_voices     = true;  ///< the voices are on
    double                  m_now        = 0.0;   ///< the time of the last frame
    std::string             m_cue;                ///< the cue wanted
    std::vector<SlotT>      m_slots;              ///< the streams still sounding, the newest last
    float                   m_duck       = 1.0f;  ///< how far the loop is lowered for a sting or a voice, 0 to 1
    double                  m_stingUntil = 0.0;   ///< a stinger sounds until then
    double                  m_voiceUntil = 0.0;   ///< a voice sounds until then
    double                  m_laterAt    = -1.0;  ///< the voice waiting is due then (-1: none)
    std::string             m_laterWho;           ///< and who says it
    std::string             m_laterLine;          ///< and what
    std::uint64_t           m_rng        = 0x9E3779B97F4A7C15ull; ///< the state of roll()
    std::map<std::string, Sound> m_sounds;        ///< loaded stingers and voices by path
};

} // namespace app
