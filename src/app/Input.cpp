/** @file Input.cpp
 *  @brief The pure parts of the input: touch targets, momentum scrolling, the table's keys, the scripts.
 *  @author DokoCount
 */
#include "app/Input.h"

#include "raylib.h" // only the numbers of the keys

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace app
{

namespace
{

/** @brief Splits a script into tokens at commas, semicolons and spaces.
 *  @param[in] script the script
 *  @return the tokens, none empty
 */
std::vector<std::string> tokens( const std::string &script )
{
    std::vector<std::string> out;
    std::string              now;
    for ( const char c : script )
    {
        if ( c == ',' || c == ';' || c == ' ' || c == '\t' || c == '\n' )
        {
            if ( !now.empty() )
                out.push_back( now );
            now.clear();
        }
        else
            now += c;
    }
    if ( !now.empty() )
        out.push_back( now );
    return out;
}

/** @brief The numbers after the colon of a pointer's step ("t:360,900").
 *  @param[in] text the numbers, separated by commas
 *  @return them
 */
std::vector<float> numbers( const std::string &text )
{
    std::vector<float> out;
    std::stringstream  in( text );
    std::string        one;
    while ( std::getline( in, one, ',' ) )
        if ( !one.empty() )
            out.push_back( static_cast<float>( std::atof( one.c_str() ) ) );
    return out;
}

} // namespace

int touchTarget( const std::vector<FocusBoxT> &boxes, float x, float y, float slop )
{
    int   best = -1;
    float near = 0.0f;
    for ( size_t i = 0; i < boxes.size(); ++i )
    {
        const FocusBoxT &b  = boxes[ i ];
        const float      dx = std::max( { b.m_x - x, 0.0f, x - ( b.m_x + b.m_w ) } );
        const float      dy = std::max( { b.m_y - y, 0.0f, y - ( b.m_y + b.m_h ) } );
        const float      d  = std::hypot( dx, dy );
        if ( d > slop )
            continue;
        // Inside wins; of the boxes beside the touch the nearest edge.
        if ( best < 0 || d < near )
        {
            best = static_cast<int>( i );
            near = d;
        }
    }
    return best;
}

float dragScroll( float offset, float least, float delta )
{
    // Past an end the list gives only part of the way, and never more than Overshoot.
    const bool past = offset > 0.0f || offset < least;
    float      next = offset + ( past ? delta * Rubber : delta );
    if ( !past && ( next > 0.0f || next < least ) )
    {
        const float bound = next > 0.0f ? 0.0f : least;
        next              = bound + ( next - bound ) * Rubber;
    }
    return std::clamp( next, least - Overshoot, Overshoot );
}

float glideScroll( float offset, float least, float &velocity, float dt )
{
    offset += velocity * dt;
    velocity *= std::exp( -Friction * dt );
    if ( offset > 0.0f || offset < least )
    {
        // Past an end: the glide is caught quickly and the list springs back.
        const float bound = offset > 0.0f ? 0.0f : least;
        velocity *= std::exp( -6.0f * Friction * dt );
        offset = bound + ( offset - bound ) * std::exp( -Spring * dt );
        if ( std::fabs( offset - bound ) < 0.5f )
            offset = bound;
        offset = std::clamp( offset, least - Overshoot, Overshoot );
    }
    if ( std::fabs( velocity ) < StopSpeed )
        velocity = 0.0f;
    return offset;
}

float dragVelocity( float velocity, float delta, float dt )
{
    if ( dt <= 0.0f )
        return velocity;
    return 0.4f * velocity + 0.6f * ( delta / dt );
}

int handKeyIndex( int key )
{
    if ( key >= KEY_ONE && key <= KEY_NINE )
        return key - KEY_ONE;
    if ( key >= KEY_KP_1 && key <= KEY_KP_9 )
        return key - KEY_KP_1;
    if ( key == KEY_ZERO || key == KEY_KP_0 )
        return 9;
    if ( key == KEY_Q )
        return 10;
    if ( key == KEY_W )
        return 11;
    return -1;
}

TableKeyE tableKey( int key )
{
    switch ( key )
    {
    case KEY_T: return TableKeyE::TIP;
    case KEY_S: return TableKeyE::CRIB;
    case KEY_Z:
    case KEY_Y: // the keys are named by their place on an English keyboard: the German Z lies where Y is
    case KEY_BACKSPACE: return TableKeyE::UNDO;
    case KEY_A: return TableKeyE::CALL;
    case KEY_N: return TableKeyE::NEXT;
    default: return TableKeyE::NONE;
    }
}

bool padStep( char c )
{
    static const std::string steps = "udlr<>[]abxyvs.";
    return steps.find( c ) != std::string::npos;
}

std::string parseKeyScript( const std::string &script, std::vector<KeyStepT> &steps )
{
    struct NamedT
    {
        const char *m_name; ///< the token
        int         m_key;  ///< the key
    };
    static const NamedT named[] = { { "enter", KEY_ENTER },   { "space", KEY_SPACE }, { "esc", KEY_ESCAPE },
                                    { "back", KEY_BACK },     { "bksp", KEY_BACKSPACE }, { "tab", KEY_TAB },
                                    { "up", KEY_UP },         { "down", KEY_DOWN },   { "left", KEY_LEFT },
                                    { "right", KEY_RIGHT },   { "pgup", KEY_PAGE_UP }, { "pgdn", KEY_PAGE_DOWN },
                                    { "f11", KEY_F11 } };
    steps.clear();
    for ( std::string token : tokens( script ) )
    {
        KeyStepT step;
        for ( ;; )
        {
            if ( token.rfind( "ctrl+", 0 ) == 0 )
                step.m_ctrl = true;
            else if ( token.rfind( "shift+", 0 ) == 0 )
                step.m_shift = true;
            else if ( token.rfind( "alt+", 0 ) == 0 )
                step.m_alt = true;
            else
                break;
            token.erase( 0, token.find( '+' ) + 1 );
        }
        if ( token == "." )
        {
            steps.push_back( step );
            continue;
        }
        if ( token.size() == 1 && token[ 0 ] >= '0' && token[ 0 ] <= '9' )
        {
            step.m_key  = KEY_ZERO + ( token[ 0 ] - '0' );
            step.m_char = step.m_ctrl || step.m_alt ? 0 : token[ 0 ];
        }
        else if ( token.size() == 1 && token[ 0 ] >= 'a' && token[ 0 ] <= 'z' )
        {
            step.m_key  = KEY_A + ( token[ 0 ] - 'a' );
            step.m_char = step.m_ctrl || step.m_alt ? 0 : ( step.m_shift ? token[ 0 ] - 'a' + 'A' : token[ 0 ] );
        }
        else
        {
            for ( const NamedT &n : named )
                step.m_key = token == n.m_name ? n.m_key : step.m_key;
            step.m_char = step.m_key == KEY_SPACE && !step.m_ctrl && !step.m_alt ? ' ' : 0;
        }
        if ( step.m_key == 0 )
            return token;
        steps.push_back( step );
    }
    return {};
}

std::string parsePointerScript( const std::string &script, std::vector<PointerStepT> &steps, bool &mouse )
{
    steps.clear();
    mouse = false;
    bool first = true;
    // Steps are separated by semicolons and spaces; commas belong to a step.
    std::vector<std::string> parts;
    std::string              now;
    for ( const char c : script )
    {
        if ( c == ';' || c == ' ' || c == '\n' )
        {
            if ( !now.empty() )
                parts.push_back( now );
            now.clear();
        }
        else
            now += c;
    }
    if ( !now.empty() )
        parts.push_back( now );
    for ( const std::string &part : parts )
    {
        if ( first && part == "mouse" )
        {
            mouse = true;
            first = false;
            continue;
        }
        first = false;
        if ( part.size() < 3 || part[ 1 ] != ':' )
            return part;
        const std::vector<float> v = numbers( part.substr( 2 ) );
        PointerStepT             s;
        switch ( part[ 0 ] )
        {
        case 't':
            if ( v.size() != 2 )
                return part;
            s = { PointerE::TAP, v[ 0 ], v[ 1 ], v[ 0 ], v[ 1 ], 3, 0.0f };
            break;
        case 'd':
            if ( v.size() != 5 || v[ 4 ] < 1.0f )
                return part;
            s = { PointerE::DRAG, v[ 0 ], v[ 1 ], v[ 2 ], v[ 3 ], static_cast<int>( v[ 4 ] ) + 2, 0.0f };
            break;
        case 'h':
            if ( v.size() != 3 || v[ 2 ] < 1.0f )
                return part;
            s = { PointerE::HOLD, v[ 0 ], v[ 1 ], v[ 0 ], v[ 1 ], static_cast<int>( v[ 2 ] ) + 1, 0.0f };
            break;
        case 'w':
            if ( v.size() != 3 )
                return part;
            s = { PointerE::WHEEL, v[ 0 ], v[ 1 ], v[ 0 ], v[ 1 ], 2, v[ 2 ] };
            break;
        case 'r':
            if ( v.size() != 2 )
                return part;
            s = { PointerE::RIGHT, v[ 0 ], v[ 1 ], v[ 0 ], v[ 1 ], 2, 0.0f };
            break;
        case 'p':
            if ( v.size() != 1 || v[ 0 ] < 1.0f )
                return part;
            s.m_kind   = PointerE::WAIT;
            s.m_frames = static_cast<int>( v[ 0 ] );
            break;
        default: return part;
        }
        steps.push_back( s );
    }
    return {};
}

long pointerScriptLength( const std::vector<PointerStepT> &steps )
{
    long frames = 0;
    for ( const PointerStepT &s : steps )
        frames += s.m_frames;
    return frames;
}

PointerStateT pointerAt( const std::vector<PointerStepT> &steps, long frame )
{
    PointerStateT state;
    if ( frame < 0 )
        return state;
    float lastX = 0.0f, lastY = 0.0f;
    for ( const PointerStepT &s : steps )
    {
        if ( frame >= s.m_frames )
        {
            frame -= s.m_frames;
            if ( s.m_kind != PointerE::WAIT )
            {
                lastX = s.m_kind == PointerE::DRAG ? s.m_x1 : s.m_x0;
                lastY = s.m_kind == PointerE::DRAG ? s.m_y1 : s.m_y0;
            }
            continue;
        }
        state.m_active = true;
        state.m_x      = s.m_kind == PointerE::WAIT ? lastX : s.m_x0;
        state.m_y      = s.m_kind == PointerE::WAIT ? lastY : s.m_y0;
        const long last = s.m_frames - 1; // the release frame of the steps that press
        switch ( s.m_kind )
        {
        case PointerE::TAP:
        case PointerE::HOLD: state.m_down = frame < last; break;
        case PointerE::DRAG:
        {
            // Down at the start, then along the way in s.m_frames - 2 moves, up at the end.
            const long  moves = std::max( 1L, last - 1 );
            const float t     = std::clamp( static_cast<float>( frame ) / static_cast<float>( moves ), 0.0f, 1.0f );
            state.m_x         = s.m_x0 + ( s.m_x1 - s.m_x0 ) * t;
            state.m_y         = s.m_y0 + ( s.m_y1 - s.m_y0 ) * t;
            state.m_down      = frame < last;
            break;
        }
        case PointerE::WHEEL: state.m_wheel = frame == 0 ? s.m_wheel : 0.0f; break;
        case PointerE::RIGHT: state.m_right = frame == 0; break;
        case PointerE::WAIT: break;
        }
        return state;
    }
    return state;
}

} // namespace app
