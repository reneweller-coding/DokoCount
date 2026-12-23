/** @file CodeEntry.cpp
 *  @brief „Partie teilen“ on the screen: handing a text to others (the share menu under Android, the clipboard
 *         elsewhere), the page „Code eingeben“ with its keys, and the start of a shared game.
 *
 *  A shared game is played like a practice position: the running list is set aside in its own file and comes back
 *  afterwards, nothing is counted. The result compares it with how it went for the one who shared it.
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include "trainer_core/ShareCode.h"

#include <algorithm>
#include <fstream>

#if defined( __ANDROID__ )
#include <android_native_app_glue.h>
#include <jni.h>
extern "C" struct android_app *GetAndroidApp( void );
#endif

namespace app
{

namespace
{

#if defined( __ANDROID__ )
/** The Java side for the length of a call: attached to this thread, its local objects let go at the end. */
class JavaT
{
public:
    /** @brief Attaches the thread. */
    JavaT()
    {
        ANativeActivity *activity = GetAndroidApp()->activity;
        m_vm                      = activity->vm;
        m_activity                = activity->clazz;
        if ( m_vm->GetEnv( reinterpret_cast<void **>( &m_env ), JNI_VERSION_1_6 ) == JNI_EDETACHED )
            m_attached = m_vm->AttachCurrentThread( &m_env, nullptr ) == JNI_OK;
        if ( m_env )
            m_env->PushLocalFrame( 32 );
    }

    /** @brief Clears what went wrong on the Java side and detaches the thread again. */
    ~JavaT()
    {
        if ( m_env )
        {
            failed();
            m_env->PopLocalFrame( nullptr );
        }
        if ( m_attached )
            m_vm->DetachCurrentThread();
    }

    JavaT( const JavaT & )            = delete;
    JavaT &operator=( const JavaT & ) = delete;

    /** @brief Whether the last call threw; the exception is cleared.
     *  @return true then
     */
    bool failed() const
    {
        if ( !m_env->ExceptionCheck() )
            return false;
        m_env->ExceptionClear();
        return true;
    }

    /** @brief Calls a method that returns an object.
     *  @param[in] on the object
     *  @param[in] name the method
     *  @param[in] signature its signature
     *  @param[in] args its arguments
     *  @return the object, null on any failure
     */
    template <typename... ArgsT>
    jobject call( jobject on, const char *name, const char *signature, ArgsT... args ) const
    {
        if ( !on )
            return nullptr;
        const jmethodID m = m_env->GetMethodID( m_env->GetObjectClass( on ), name, signature );
        if ( failed() || !m )
            return nullptr;
        jobject out = m_env->CallObjectMethod( on, m, args... );
        return failed() ? nullptr : out;
    }

    JavaVM *m_vm       = nullptr; ///< the virtual machine
    JNIEnv *m_env      = nullptr; ///< this thread's way into it
    jobject m_activity = nullptr; ///< the activity
    bool    m_attached = false;   ///< attached here, so detached here
};

/** @brief Opens Android's share menu with a text.
 *  @param[in] text the text
 *  @return false when that is not possible
 */
bool shareMenu( const std::string &text )
{
    const JavaT java;
    if ( !java.m_env )
        return false;
    JNIEnv         *env  = java.m_env;
    const jclass    type = env->FindClass( "android/content/Intent" );
    const jmethodID make = env->GetMethodID( type, "<init>", "(Ljava/lang/String;)V" );
    jobject         send = env->NewObject( type, make, env->NewStringUTF( "android.intent.action.SEND" ) );
    java.call( send, "setType", "(Ljava/lang/String;)Landroid/content/Intent;", env->NewStringUTF( "text/plain" ) );
    java.call( send, "putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
               env->NewStringUTF( "android.intent.extra.TEXT" ), env->NewStringUTF( text.c_str() ) );
    const jmethodID choose = env->GetStaticMethodID(
        type, "createChooser", "(Landroid/content/Intent;Ljava/lang/CharSequence;)Landroid/content/Intent;" );
    if ( java.failed() || !send || !choose )
        return false;
    jobject         menu  = env->CallStaticObjectMethod( type, choose, send, static_cast<jobject>( nullptr ) );
    const jmethodID start = env->GetMethodID( env->GetObjectClass( java.m_activity ), "startActivity",
                                              "(Landroid/content/Intent;)V" );
    if ( java.failed() || !menu || !start )
        return false;
    env->CallVoidMethod( java.m_activity, start, menu );
    return !java.failed();
}

/** @brief The text in Android's clipboard.
 *  @return it, empty when there is none
 */
std::string clipboard()
{
    const JavaT java;
    if ( !java.m_env )
        return {};
    JNIEnv *env     = java.m_env;
    jobject manager = java.call( java.m_activity, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;",
                                 env->NewStringUTF( "clipboard" ) );
    jobject clip    = java.call( manager, "getPrimaryClip", "()Landroid/content/ClipData;" );
    jobject item    = java.call( clip, "getItemAt", "(I)Landroid/content/ClipData$Item;", 0 );
    jobject chars   = java.call( item, "coerceToText", "(Landroid/content/Context;)Ljava/lang/CharSequence;",
                                 java.m_activity );
    const auto text = static_cast<jstring>( java.call( chars, "toString", "()Ljava/lang/String;" ) );
    if ( !text )
        return {};
    const char       *bytes = env->GetStringUTFChars( text, nullptr );
    const std::string out   = bytes ? bytes : "";
    if ( bytes )
        env->ReleaseStringUTFChars( text, bytes );
    return out;
}
#else
/** @brief The text in the clipboard.
 *  @return it, empty when there is none
 */
std::string clipboard()
{
    const char *text = GetClipboardText();
    return text ? text : "";
}
#endif

} // namespace

void App::shareText( const std::string &text )
{
    if ( m_options.automatic() )
        return; // an automatic run leaves the user's clipboard alone
#if defined( __ANDROID__ )
    if ( shareMenu( text ) )
        return;
    m_toast = m_ui.text( "share.failed" );
#else
    SetClipboardText( text.c_str() );
    m_toast = m_ui.text( "share.copied" );
#endif
    m_toastUntil = m_now + 3.0;
}

void App::shareGame( const doko::Round &round )
{
    const std::optional<trainer::SharedGameT> game = trainer::sharedGame( round );
    if ( !game )
        return;
    const doko::OtherT &o = game->m_other;
    shareText( m_ui.text( "share.text", { trainer::shareCode( *game ),
                                          m_ui.text( "party." + std::to_string( static_cast<int>( o.m_party ) ) ),
                                          std::to_string( o.m_augen ),
                                          ( o.m_points > 0 ? "+" : "" ) + std::to_string( o.m_points ) } ) );
}

void App::startShared( const trainer::SharedGameT &game )
{
    FreeT &f = m_free;
    loadRound();
    if ( !f.m_original && !f.m_round.m_practice && !f.m_round.m_hands[ 0 ].empty() )
    {
        // The running round is set aside, also in a file, so that it survives the app being closed.
        f.m_original = f.m_round;
        std::ofstream out( originalPath(), std::ios::binary | std::ios::trunc );
        out << f.m_round.save();
    }
    f.m_round = trainer::sharedRound( game );
    f.m_step  = 0;
    f.m_last.reset();
    f.m_tip.reset();
    f.m_asking     = false;
    f.m_roundEnded = false;
    f.m_resultAt   = -1.0;
    f.m_dealAt     = !fast() ? m_now : -1.0;
    if ( f.m_dealAt >= 0.0 )
        m_ui.soundDeal();
    m_autoAt = m_now + pause( 0.05, 4.5 );
    saveRound();
    m_screen = ScreenE::FREE;
}

void App::codeEntry()
{
    const CodeLayoutT l    = codeLayout( m_ui.fit() );
    const bool        wide = l.m_wide;
    if ( m_ui.toolButton( middleOf( l.m_back ), IconE::CHEVRON_LEFT, "", false, l.m_back.m_w ) )
    {
        m_screen = ScreenE::HOME;
        return;
    }
    const float title = wide ? 30.0f : 36.0f, small = wide ? 17.0f : 20.0f, body = wide ? 19.0f : 23.0f;
    m_ui.draw( m_ui.text( "code.title" ), l.m_title.m_x, l.m_title.m_y - 2.0f, title, theme::TitleGold, AlignE::LEFT,
               FontE::TITLE );
    const std::string sub = m_ui.text( "code.sub" );
    m_ui.draw( sub, l.m_title.m_x, l.m_title.m_y + title * 1.25f, m_ui.fitted( sub, small, l.m_title.m_w ),
               theme::Soft );

    // Typed on a keyboard, or pasted: a whole message will do, the code is found in it.
    std::string next = m_code + trainer::shareSigns( m_ui.ctrl() ? std::string() : m_ui.typed() );
    if ( m_ui.key( KEY_BACKSPACE ) && !next.empty() )
        next.pop_back();
    bool paste = m_ui.ctrl() && m_ui.key( KEY_V );

    // The code in its groups; the signs still to come as faint places.
    const Rectangle box = rectOf( l.m_code );
    m_ui.glass( box, 22.0f );
    const std::optional<trainer::SharedGameT> game = trainer::parseShareCode( m_code );
    const bool                                full = static_cast<int>( m_code.size() ) == trainer::ShareLength;
    {
        const int   perRow = wide ? trainer::ShareLength / 2 : trainer::ShareLength;
        const float gap    = wide ? 24.0f : 18.0f;
        const float cell   = ( box.width - 40.0f - ( perRow / trainer::ShareGroup - 1 ) * gap ) / perRow;
        const float rowH   = ( box.height - 32.0f ) * trainer::ShareGroup * ( perRow / trainer::ShareGroup ) /
                           trainer::ShareLength;
        for ( int i = 0; i < trainer::ShareLength; ++i )
        {
            const int   col  = i % perRow;
            const float x    = box.x + 20.0f + col * cell + ( col / trainer::ShareGroup ) * gap;
            const float y    = box.y + 16.0f + ( i / perRow ) * rowH;
            const bool  here = i < static_cast<int>( m_code.size() );
            const float size = std::min( cell * 1.35f, rowH * 0.62f );
            const Color ink  = !here ? theme::Mute : game ? theme::MintText : full ? theme::AmberText : theme::Cream;
            if ( here )
                m_ui.draw( m_code.substr( i, 1 ), x + cell * 0.5f, y + ( rowH - size * 1.2f ) * 0.5f, size, ink,
                           AlignE::CENTRE, FontE::SEMIBOLD );
            const bool cursor = i == static_cast<int>( m_code.size() );
            DrawRectangleRec( { x + 3.0f, y + rowH - 8.0f, cell - 6.0f, cursor ? 3.0f : 1.5f },
                              cursor ? theme::Gold : Fade( theme::Soft, 0.4f ) );
        }
    }

    // What the code holds, or what the page is for.
    {
        const Rectangle info = rectOf( l.m_info );
        m_ui.glass( info, 22.0f );
        const float pad = 20.0f, x = info.x + pad, w = info.width - 2.0f * pad;
        float       y = info.y + pad;
        if ( game )
        {
            m_ui.heading( m_ui.text( "code.found" ), x, y, small, theme::MintText );
            y += small + 14.0f;
            // Who sits at the table.
            const float r = wide ? 24.0f : 28.0f, step = w / 3.0f;
            for ( int s = 0; s < 3; ++s )
            {
                const Vector2 c = { x + step * ( s + 0.5f ), y + r };
                drawCharacterMedal( c, game->m_cast[ s ], r );
                const std::string name =
                    m_ui.text( std::string( "char." ) + doko::character( game->m_cast[ s ] ).m_id );
                m_ui.draw( name, c.x, c.y + r + 6.0f, m_ui.fitted( name, small, step - 8.0f, FontE::MEDIUM ),
                           theme::Cream, AlignE::CENTRE, FontE::MEDIUM );
            }
            y += 2.0f * r + small + 26.0f;
            const std::string level =
                m_ui.text( "free.level", { m_ui.text( "level." + std::to_string( game->m_level ) ) } );
            y += m_ui.drawWrapped( level, x, y, w, body, theme::Cream, AlignE::LEFT, FontE::MEDIUM ) + 6.0f;
            y += m_ui.drawWrapped( rulesLine( game->m_rules ), x, y, w, small, theme::Soft ) + 12.0f;
            m_ui.drawWrapped( m_ui.text( "code.note" ), x, y, w, small, theme::Soft );
        }
        else if ( full )
        {
            y += m_ui.drawWrapped( m_ui.text( "code.wrong" ), x, y, w, body, theme::AmberText, AlignE::LEFT,
                                   FontE::SEMIBOLD ) +
                 8.0f;
            m_ui.drawWrapped( m_ui.text( "code.wrong.sub" ), x, y, w, small, theme::Soft );
        }
        else
            m_ui.drawWrapped( m_ui.text( "code.about" ), x, y, w, body, theme::Soft );
    }

    // The keys: the 32 signs, eight in a row; below them paste, take back and the start.
    {
        const RectT k   = l.m_keys;
        const float gap = 8.0f, kw = ( k.m_w - 7.0f * gap ) / 8.0f, kh = ( k.m_h - 3.0f * gap ) / 4.0f;
        for ( int i = 0; i < 32; ++i )
        {
            const Rectangle key = { k.m_x + ( i % 8 ) * ( kw + gap ), k.m_y + ( i / 8 ) * ( kh + gap ), kw, kh };
            const bool  hit  = m_ui.card( key, 14.0f, GlassE::HIGH, !full );
            const float size = std::min( kh * 0.46f, 34.0f );
            m_ui.draw( std::string( 1, trainer::ShareSigns[ i ] ), key.x + kw * 0.5f,
                       key.y + ( kh - size * 1.2f ) * 0.5f, size, full ? theme::Mute : theme::Cream, AlignE::CENTRE, FontE::SEMIBOLD );
            if ( hit )
                next += trainer::ShareSigns[ i ];
        }
        const RectT a = l.m_actions;
        const float half = ( a.m_w - 12.0f ) * 0.5f, pillH = ( a.m_h - 12.0f ) * 0.5f;
        paste = m_ui.pill( { a.m_x, a.m_y, half, pillH }, m_ui.text( "code.paste" ), PillE::SECONDARY,
                           IconE::DOWNLOAD ) ||
                paste;
        if ( m_ui.pill( { a.m_x + half + 12.0f, a.m_y, half, pillH }, m_ui.text( "code.back" ), PillE::SECONDARY,
                        IconE::ARROW_BACK_UP, !m_code.empty() ) &&
             !next.empty() )
            next.pop_back();
        if ( game )
            m_ui.preferFocus();
        const bool go = m_ui.pill( { a.m_x, a.m_y + pillH + 12.0f, a.m_w, pillH }, m_ui.text( "code.play" ),
                                   PillE::PRIMARY, IconE::PLAYER_PLAY, game.has_value() );
        if ( game && ( go || ( m_options.m_autoplay && m_options.m_screen != "code" && m_now > m_autoAt ) ) )
        {
            startShared( *game );
            m_code.clear();
            return;
        }
    }
    if ( paste )
    {
        const std::string found = trainer::shareSigns( clipboard() );
        if ( trainer::parseShareCode( found ) )
            next = found;
        else
        {
            m_toast      = m_ui.text( "code.paste_none" );
            m_toastUntil = m_now + 3.0;
        }
    }
    m_code = next.substr( 0, trainer::ShareLength );
    if ( wide && m_ui.hintsShown() )
        m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.press" ) },
                         { {}, { m_ui.text( "key.arrows" ), m_ui.text( "key.tab" ) }, m_ui.text( "hint.move" ) },
                         { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "hint.back" ) } },
                       l.m_hint.m_x );
}

} // namespace app
