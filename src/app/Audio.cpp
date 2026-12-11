/** @file Audio.cpp
 *  @brief Music and voices.
 *  @author DokoCount
 */
#include "app/Audio.h"

#include <algorithm>
#include <cstdio>
#include <ctime>

namespace app
{

namespace
{

/** The music's gain per level (off, quiet, middle, loud). Even the loudest stays below the effects' loudest: the
 *  loops lie at about -22 LUFS with peaks around -4 dBFS, the effects at about -12 dBFS and below. */
constexpr float MusicGain[ Audio::MusicLevels ] = { 0.0f, 0.18f, 0.32f, 0.5f };

constexpr float VoiceGain    = 0.5f;  ///< the voices (-18 LUFS) play at this gain, above the music
constexpr float DuckVoice    = 0.55f; ///< the loop's factor while a voice speaks
constexpr float DuckSting    = 0.2f;  ///< the loop's factor while a stinger plays
constexpr double DryVoice    = 1.5;   ///< without a device: how long a voice is taken to last
constexpr double DrySting    = 5.0;   ///< without a device: how long a stinger is taken to last

} // namespace

void Audio::open( bool device, bool log, bool watchFocus )
{
    m_device     = device;
    m_log        = log;
    m_watchFocus = watchFocus;
    m_rng ^= static_cast<std::uint64_t>( std::time( nullptr ) ) * 0xD1B54A32D192ED03ull;
}

void Audio::close()
{
    for ( SlotT &s : m_slots )
        if ( s.real )
        {
            StopMusicStream( s.m );
            UnloadMusicStream( s.m );
        }
    m_slots.clear();
    for ( auto &[ path, s ] : m_sounds )
        if ( s.frameCount > 0 )
        {
            StopSound( s );
            UnloadSound( s );
        }
    m_sounds.clear();
    m_cue.clear();
}

void Audio::setMusicLevel( int level )
{
    m_musicLevel = std::clamp( level, 0, MusicLevels - 1 );
}

int Audio::roll( int n )
{
    m_rng ^= m_rng << 13;
    m_rng ^= m_rng >> 7;
    m_rng ^= m_rng << 17;
    return n > 0 ? static_cast<int>( ( m_rng >> 11 ) % static_cast<std::uint64_t>( n ) ) : 0;
}

Sound &Audio::sound( const std::string &path )
{
    auto it = m_sounds.find( path );
    if ( it == m_sounds.end() )
    {
        Sound s = {};
        if ( m_device && FileExists( path.c_str() ) )
            s = LoadSound( path.c_str() );
        it = m_sounds.emplace( path, s ).first;
    }
    return it->second;
}

double Audio::lengthOf( const Sound &s, double fallback ) const
{
    return s.frameCount > 0 && s.stream.sampleRate > 0 ? static_cast<double>( s.frameCount ) / s.stream.sampleRate
                                                       : fallback;
}

void Audio::frame( double now, const std::string &cue )
{
    const double dt = std::clamp( now - m_now, 0.0, 0.25 );
    m_now           = now;

    if ( cue != m_cue )
    {
        // The old streams fade out (at most two at once: an older one that still fades goes at once), a new one in.
        m_cue = cue;
        for ( SlotT &s : m_slots )
            s.aim = 0.0f;
        while ( m_slots.size() > 1 )
        {
            SlotT &old = m_slots.front();
            if ( old.real )
            {
                StopMusicStream( old.m );
                UnloadMusicStream( old.m );
            }
            m_slots.erase( m_slots.begin() );
        }
        if ( !cue.empty() )
        {
            const std::string file = "music/" + cue + "_t" + std::to_string( 1 + roll( 2 ) ) + ".ogg";
            if ( m_log )
            {
                std::fprintf( stderr, "audio: %.2f s cue %s -> %s\n", now, cue.c_str(), file.c_str() );
                std::fflush( stderr );
            }
            SlotT slot;
            if ( m_device && FileExists( file.c_str() ) )
            {
                slot.m = LoadMusicStream( file.c_str() );
                if ( slot.m.frameCount > 0 )
                {
                    slot.real        = true;
                    slot.m.looping   = true;
                    PlayMusicStream( slot.m );
                }
            }
            m_slots.push_back( slot );
        }
    }

    // The duck: lowered for a stinger or a voice, back up in about a third of a second.
    const float duckTo = now < m_stingUntil ? DuckSting : now < m_voiceUntil ? DuckVoice : 1.0f;
    const float step   = static_cast<float>( dt ) * 3.0f;
    m_duck             = m_duck < duckTo ? std::min( duckTo, m_duck + step ) : std::max( duckTo, m_duck - step * 3.0f );

    // The window has lost the focus (the phone's home key): the music waits.
    const bool away = m_device && m_watchFocus && !IsWindowFocused();
    for ( SlotT &s : m_slots )
    {
        const float to = s.aim;
        s.gain         = s.gain < to ? std::min( to, s.gain + static_cast<float>( dt ) / FadeTime )
                                     : std::max( to, s.gain - static_cast<float>( dt ) / FadeTime );
        if ( !s.real )
            continue;
        if ( away != m_paused )
        {
            if ( away )
                PauseMusicStream( s.m );
            else
                ResumeMusicStream( s.m );
        }
        if ( !away )
            UpdateMusicStream( s.m );
        SetMusicVolume( s.m, s.gain * MusicGain[ m_musicLevel ] * m_duck );
    }
    m_paused = away;
    // Streams faded out are done.
    for ( auto it = m_slots.begin(); it != m_slots.end(); )
    {
        if ( it->aim <= 0.0f && it->gain <= 0.0f )
        {
            if ( it->real )
            {
                StopMusicStream( it->m );
                UnloadMusicStream( it->m );
            }
            it = m_slots.erase( it );
        }
        else
            ++it;
    }

    if ( m_laterAt >= 0.0 && now >= m_laterAt )
    {
        m_laterAt = -1.0;
        voice( m_laterWho, m_laterLine );
    }
}

double Audio::sting( const std::string &name )
{
    if ( m_musicLevel == 0 )
        return 0.0;
    const std::string file = "music/" + name + "_t" + std::to_string( 1 + roll( 2 ) ) + ".ogg";
    Sound            &s    = sound( file );
    const double      len  = lengthOf( s, DrySting );
    if ( m_log )
    {
        std::fprintf( stderr, "audio: %.2f s sting %s -> %s (%.1f s)\n", m_now, name.c_str(), file.c_str(), len );
        std::fflush( stderr );
    }
    if ( s.frameCount > 0 )
    {
        SetSoundVolume( s, MusicGain[ m_musicLevel ] * 1.4f );
        PlaySound( s );
    }
    m_stingUntil = m_now + len;
    return len;
}

bool Audio::voice( const std::string &who, const std::string &line )
{
    if ( !m_voices )
        return false;
    const std::string file = "voices/" + who + "_de_" + line + ".ogg";
    if ( m_now < m_voiceUntil )
    {
        if ( m_log )
        {
            std::fprintf( stderr, "audio: %.2f s voice %s %s skipped (a voice is still sounding)\n", m_now,
                          who.c_str(), line.c_str() );
            std::fflush( stderr );
        }
        return false;
    }
    Sound       &s   = sound( file );
    const double len = lengthOf( s, DryVoice );
    if ( m_log )
    {
        std::fprintf( stderr, "audio: %.2f s voice %s %s -> %s (%.2f s)\n", m_now, who.c_str(), line.c_str(),
                      file.c_str(), len );
        std::fflush( stderr );
    }
    if ( s.frameCount > 0 )
    {
        SetSoundVolume( s, VoiceGain );
        PlaySound( s );
    }
    m_voiceUntil = m_now + len + 0.15;
    return true;
}

void Audio::voiceLater( double delay, const std::string &who, const std::string &line )
{
    m_laterAt   = m_now + delay;
    m_laterWho  = who;
    m_laterLine = line;
}

} // namespace app
