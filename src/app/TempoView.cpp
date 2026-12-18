/** @file TempoView.cpp
 *  @brief „Tempo messen“ under „Mehr“ (docs/PLAN_1.4.md section 7, I10): the panel „Dieses Gerät“ with its entry, and
 *         the page with the measurement (trainer::TempoRun, on a thread of its own) and its result.
 *
 *  The page: at the left (in portrait on top) the state with a ring – what the measurement does, how far it has come
 *  with the item measured now and „Abbrechen“, or the verdict and what it changed; at the right (below) every item
 *  with its typical (median) and its longest time and a verdict as a chip. Leaving the page stops a measurement; a
 *  finished one is kept in the progress and sets the effort of the lesson makers on this device.
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>

namespace app
{

namespace
{

/** @brief The chip of a verdict: mint „flüssig“, gold „spürbar“, amber „langsam“.
 *  @param[in] verdict the verdict
 *  @return the chip's look
 */
ChipE chipOf( trainer::VerdictE verdict )
{
    switch ( verdict )
    {
    case trainer::VerdictE::SMOOTH: return ChipE::MINT;
    case trainer::VerdictE::NOTICEABLE: return ChipE::GOLDEN;
    default: return ChipE::AMBER;
    }
}

/** @brief The name of a measured item: the lesson's, or „Stufe „Profi““ for a level.
 *  @param[in] ui the shared parts (the texts)
 *  @param[in] id the item ("S1" …, "L2" …)
 *  @return the name
 */
std::string itemName( const Ui &ui, const std::string &id )
{
    return id[ 0 ] == 'L' ? ui.text( "tempo.level", { ui.text( "level." + id.substr( 1 ) ) } )
                          : ui.text( "lesson." + id );
}

/** @brief The word of a verdict („flüssig“ …).
 *  @param[in] ui the shared parts (the texts)
 *  @param[in] verdict the verdict
 *  @return the word
 */
std::string verdictWord( const Ui &ui, trainer::VerdictE verdict )
{
    return ui.text( "tempo.verdict." + std::to_string( static_cast<int>( verdict ) ) );
}

/** @brief What a measurement means for the lesson makers on this device.
 *  @param[in] ui the shared parts (the texts)
 *  @param[in] tempo the measurement
 *  @return the sentence
 */
std::string effortNote( const Ui &ui, const trainer::TempoT &tempo )
{
    const std::string share = std::to_string( std::lround( tempo.m_effort * 100 ) );
    return tempo.m_effort < 1.0 ? ui.text( "tempo.effort.cut", { share } ) : ui.text( "tempo.effort.full" );
}

} // namespace

float App::devicePanelHeight( float width, bool wide ) const
{
    const float entryH = wide ? 72.0f : 88.0f, sub = wide ? 16.0f : 21.0f;
    const trainer::TempoT &t = m_progress.m_tempo;
    if ( t.m_day < 0 )
        return Ui::panelExtra( true ) + entryH;
    return Ui::panelExtra( true ) + entryH + 12.0f + m_ui.measureWrapped( effortNote( m_ui, t ), width - 40.0f, sub );
}

void App::devicePanel( Rectangle box, bool wide )
{
    const float            entryH = wide ? 72.0f : 88.0f, label = wide ? 20.0f : 24.0f, sub = wide ? 16.0f : 21.0f;
    const trainer::TempoT &t      = m_progress.m_tempo;
    const Rectangle        card   = { box.x + 14.0f, box.y, box.width - 28.0f, entryH };
    const bool             hit    = m_ui.card( card, 16.0f, GlassE::PLAIN );
    m_ui.icon( IconE::CLOCK, { card.x + 30.0f, card.y + entryH * 0.5f }, wide ? 28.0f : 34.0f, theme::GoldText );
    const float tx = card.x + 62.0f, room = card.width - 62.0f - 44.0f;
    m_ui.draw( m_ui.text( "more.tempo" ), tx, card.y + entryH * 0.5f - label - 1.0f, label, theme::Cream, AlignE::LEFT,
               FontE::SEMIBOLD );
    const std::string line =
        t.m_day < 0 ? m_ui.text( "more.tempo.sub" )
                    : m_ui.text( "more.tempo.last", { dateOf( t.m_day ), verdictWord( m_ui, trainer::overall( t ) ) } );
    drawLines( m_ui, line, tx, card.y + entryH * 0.5f + 3.0f, room, sub, theme::Soft, 1 );
    m_ui.icon( IconE::CHEVRON_RIGHT, { card.x + card.width - 24.0f, card.y + entryH * 0.5f }, 24.0f, theme::Soft );
    if ( t.m_day >= 0 )
        m_ui.drawWrapped( effortNote( m_ui, t ), box.x + 20.0f, card.y + entryH + 12.0f, box.width - 40.0f, sub,
                          theme::Soft );
    if ( hit )
    {
        m_morePage   = MorePageE::TEMPO;
        m_pageScroll = 0.0f;
    }
}

float App::tempoPage( RectT page, bool wide )
{
    const float x = page.m_x, top = page.m_y, w = page.m_w;
    // --screen tempo and temporun measure at once (tempo ends the run when the result shows; holdtempo only looks).
    const bool hook = m_options.m_screen == "tempo" || m_options.m_screen == "temporun";
    if ( hook && !m_tempoRun && m_tempoShownAt < 0.0 )
    {
        m_tempoRun = std::make_unique<trainer::TempoRun>();
        m_tempoRun->start( m_progress.m_rules );
    }
    // A finished measurement goes into the progress and sets this device's effort at once.
    if ( m_tempoRun && m_tempoRun->finished() )
    {
        m_progress.m_tempo = m_tempoRun->result( today() );
        trainer::setEffort( m_progress.m_tempo.m_effort );
        if ( m_free.m_msPerSample <= 0.0 )
            m_free.m_msPerSample = m_progress.m_tempo.m_msPerSample;
        m_tempoRun.reset();
        m_tempoStopped = false;
        m_tempoShownAt = m_now;
        save();
    }
    if ( m_options.m_screen == "tempo" && m_tempoShownAt >= 0.0 && m_now > m_tempoShownAt + 0.5 )
        m_autoDone = true;
    const bool running = m_tempoRun && m_tempoRun->running();
    // An automatic run's frames come as fast as they can: give the measurement the processor.
    if ( running && m_options.automatic() )
        std::this_thread::sleep_for( std::chrono::milliseconds( 15 ) );

    // The head: back, the title, what the page is for.
    if ( m_ui.toolButton( { x + 26.0f, top + 28.0f }, IconE::CHEVRON_LEFT, "", false, 56.0f ) )
    {
        m_morePage   = MorePageE::MAIN;
        m_pageScroll = 0.0f;
        return 0.0f;
    }
    m_ui.draw( m_ui.text( "tempo.title" ), x + 76.0f, top + 4.0f, wide ? 36.0f : 42.0f, theme::TitleGold, AlignE::LEFT,
               FontE::TITLE );
    const float subSize = wide ? 18.0f : 21.0f;
    drawLines( m_ui, m_ui.text( "tempo.sub" ), x + 76.0f, top + ( wide ? 50.0f : 58.0f ), w - 76.0f, subSize,
               theme::Soft, 2 );
    const float y0 = top + ( wide ? 104.0f : 140.0f );

    const std::vector<RectT> cols = wide ? columns( { x, y0, w, 0.0f }, { 1.0f, 1.45f }, 20.0f )
                                         : std::vector<RectT>{ { x, y0, w, 0.0f }, { x, y0, w, 0.0f } };
    const trainer::TempoT   &last = m_progress.m_tempo;
    const std::vector<trainer::TempoItemT> measured = running ? m_tempoRun->items() : last.m_items;
    const float body = wide ? 18.0f : 22.0f, small = wide ? 16.0f : 20.0f;

    // The state: a ring, what is going on, the action.
    float stateH = 0.0f;
    {
        const RectT     col  = cols[ 0 ];
        const float     pad  = 22.0f, in = col.m_w - 2.0f * pad, r = wide ? 58.0f : 66.0f;
        const float     pillH = wide ? 56.0f : 72.0f;
        std::string     text;
        std::string     head;
        if ( running )
        {
            const int count = static_cast<int>( m_tempoRun->ids().size() );
            const int at    = std::clamp( m_tempoRun->current(), 0, count - 1 );
            const int left  = static_cast<int>(
                std::ceil( ( 1.0f - m_tempoRun->share() ) * count * static_cast<float>( trainer::TempoItemSeconds ) ) );
            head = m_ui.text( "tempo.running" );
            text = itemName( m_ui, m_tempoRun->ids()[ at ] ) + "\n" +
                   m_ui.text( "tempo.left", { std::to_string( std::max( 1, left ) ) } );
        }
        else if ( last.m_day >= 0 )
        {
            head = m_ui.text( "tempo.when", { dateOf( last.m_day ) } );
            text = effortNote( m_ui, last );
            if ( m_tempoStopped )
                text = m_ui.text( "tempo.stopped" ) + "\n" + text;
        }
        else
        {
            head = m_ui.text( "tempo.none" );
            text = m_ui.text( m_tempoStopped ? "tempo.stopped" : "tempo.about" );
            if ( m_tempoStopped )
                text += "\n" + m_ui.text( "tempo.about" );
        }
        // The lines of the text, each paragraph wrapped.
        std::vector<std::string> paragraphs;
        for ( size_t from = 0;; )
        {
            const size_t end = text.find( '\n', from );
            paragraphs.push_back( text.substr( from, end == std::string::npos ? std::string::npos : end - from ) );
            if ( end == std::string::npos )
                break;
            from = end + 1;
        }
        float textH = 0.0f;
        for ( const std::string &p : paragraphs )
            textH += m_ui.measureWrapped( p, in, body, FontE::TEXT ) + 6.0f;
        const float chipH = wide ? 36.0f : 44.0f;
        const bool  verdictShown = !running && last.m_day >= 0;
        stateH = 24.0f + 2.0f * r + 18.0f + ( verdictShown ? chipH + 14.0f : 0.0f ) + small * 1.3f + 8.0f + textH +
                 16.0f + pillH + 22.0f;
        const Rectangle box = { col.m_x, col.m_y, col.m_w, stateH };
        m_ui.glass( box, 22.0f, running ? GlassE::GOLDEN : GlassE::PLAIN );
        const Vector2 c = { box.x + box.width * 0.5f, box.y + 24.0f + r };
        if ( running )
            m_ui.progressRing( c, r, m_tempoRun->share(),
                               std::to_string( static_cast<int>( m_tempoRun->share() * 100.0f + 0.5f ) ) + " %" );
        else
        {
            m_ui.progressRing( c, r, last.m_day >= 0 ? 1.0f : 0.0f, "" );
            m_ui.icon( last.m_day >= 0 ? IconE::CHECK : IconE::CLOCK, c, r * 0.85f, theme::GoldText );
        }
        float ty = box.y + 24.0f + 2.0f * r + 18.0f;
        if ( verdictShown )
        {
            const trainer::VerdictE v    = trainer::overall( last );
            const std::string       word = m_ui.text( "tempo.overall", { verdictWord( m_ui, v ) } );
            m_ui.chip( c.x, ty, word, v == trainer::VerdictE::SMOOTH ? IconE::CHECK : IconE::CLOCK, chipOf( v ),
                       AlignE::CENTRE, chipH );
            ty += chipH + 14.0f;
        }
        m_ui.heading( head, box.x + pad, ty, small, running ? theme::GoldText : theme::Mute );
        ty += small * 1.3f + 8.0f;
        for ( size_t i = 0; i < paragraphs.size(); ++i )
            ty += m_ui.drawWrapped( paragraphs[ i ], box.x + pad, ty, in, body,
                                    i == 0 && running ? theme::Cream : theme::Soft ) +
                  6.0f;
        const Rectangle pill = { box.x + pad, box.y + stateH - 22.0f - pillH, in, pillH };
        if ( running )
        {
            if ( m_ui.pill( pill, m_ui.text( "tempo.stop" ), PillE::SECONDARY, IconE::X ) )
            {
                m_tempoRun->cancel(); // kept until the next start: the rest of this frame still looks at it
                m_tempoStopped = true;
            }
        }
        else
        {
            m_ui.preferFocus();
            if ( m_ui.pill( pill, m_ui.text( last.m_day >= 0 ? "tempo.again" : "tempo.start" ),
                            last.m_day >= 0 ? PillE::SECONDARY : PillE::PRIMARY, IconE::PLAYER_PLAY ) )
            {
                m_tempoRun = std::make_unique<trainer::TempoRun>();
                m_tempoRun->start( m_progress.m_rules );
                m_tempoStopped = false;
            }
        }
    }

    // The list: every item with its typical and its longest time and the verdict; the item measured now in gold.
    float listH = 0.0f;
    {
        const RectT  col   = wide ? cols[ 1 ] : RectT{ x, y0 + stateH + 18.0f, w, 0.0f };
        const float  rowH  = wide ? 42.0f : 56.0f, moveH = wide ? 56.0f : 76.0f, groupH = wide ? 36.0f : 48.0f;
        const float  chipH = wide ? 32.0f : 38.0f;
        const auto  &ids   = trainer::tempoItems();
        int          moves = 0;
        for ( const std::string &id : ids )
            moves += id[ 0 ] == 'L' ? 1 : 0;
        const int tasks = static_cast<int>( ids.size() ) - moves;
        listH           = Ui::panelExtra( true ) + 2.0f * groupH + tasks * rowH + moves * moveH;
        float ry        = m_ui.panel( { col.m_x, col.m_y, col.m_w, listH }, m_ui.text( "tempo.result" ) );
        const float left = col.m_x + 20.0f, right = col.m_x + col.m_w - 20.0f;
        const float chipW = wide ? 112.0f : 124.0f, valueW = wide ? 84.0f : 96.0f;
        const float slowRight = right - chipW - 16.0f, typRight = slowRight - valueW; // the columns' right edges
        auto        value = [&]( double ms )
        {
            if ( ms < 1.0 )
                return m_ui.text( "tempo.ms", { "< 1" } );
            if ( ms < 1000.0 )
                return m_ui.text( "tempo.ms", { std::to_string( static_cast<int>( std::lround( ms ) ) ) } );
            const long tenths = std::lround( ms / 100.0 );
            return m_ui.text( "tempo.s", { std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 ) } );
        };
        bool movesBegun = false;
        for ( size_t i = 0; i < ids.size(); ++i )
        {
            const std::string &id   = ids[ i ];
            const bool         move = id[ 0 ] == 'L';
            if ( i == 0 || ( move && !movesBegun ) )
            {
                // A group's heading with the columns' names.
                movesBegun = movesBegun || move;
                const float hy = ry + groupH - small - 10.0f;
                m_ui.heading( m_ui.text( move ? "tempo.group.moves" : "tempo.group.tasks" ), left, hy, small * 0.85f,
                              theme::Mute );
                m_ui.draw( m_ui.text( "tempo.col.median" ), typRight, hy, small * 0.85f, theme::Mute, AlignE::RIGHT );
                m_ui.draw( m_ui.text( "tempo.col.slowest" ), slowRight, hy, small * 0.85f, theme::Mute, AlignE::RIGHT );
                ry += groupH;
            }
            const float h = move ? moveH : rowH;
            const trainer::TempoItemT *item = nullptr;
            for ( const trainer::TempoItemT &m : measured )
                if ( m.m_id == id )
                    item = &m;
            const bool now = running && !item && m_tempoRun->current() < static_cast<int>( m_tempoRun->ids().size() ) &&
                             m_tempoRun->ids()[ m_tempoRun->current() ] == id;
            const std::string name = itemName( m_ui, id );
            const Color ink  = now ? theme::GoldText : item ? theme::Cream : Fade( theme::Cream, 0.6f );
            const float nameY = move ? ry + h * 0.5f - body - 1.0f : ry + ( h - body ) * 0.5f;
            m_ui.draw( name, left, nameY, m_ui.fitted( name, body, typRight - valueW - left, FontE::MEDIUM ), ink,
                       AlignE::LEFT, FontE::MEDIUM );
            if ( move )
            {
                // The samples the time budget allows this device, and whether it had to cut them.
                const int         own  = doko::levelSamples( id[ 1 ] - '0' );
                const bool        cut  = item && item->m_samples > 0 && item->m_samples < own;
                const std::string line = cut ? m_ui.text( "tempo.cut", { std::to_string( item->m_samples ),
                                                                         std::to_string( own ) } )
                                             : m_ui.text( "tempo.samples", { std::to_string( own ) } );
                m_ui.draw( line, left, ry + h * 0.5f + 3.0f, m_ui.fitted( line, small, typRight - valueW - left ),
                           cut ? theme::AmberText : theme::Mute );
            }
            const float vy = ry + ( h - body ) * 0.5f;
            if ( item )
            {
                m_ui.draw( value( item->m_medianMs ), typRight, vy, body, theme::Cream, AlignE::RIGHT );
                m_ui.draw( value( item->m_slowestMs ), slowRight, vy, body, theme::Soft, AlignE::RIGHT );
                const trainer::VerdictE v = trainer::verdict( *item );
                m_ui.chip( right - chipW * 0.5f, ry + ( h - chipH ) * 0.5f, verdictWord( m_ui, v ), IconE::NONE,
                           chipOf( v ), AlignE::CENTRE, chipH );
            }
            else
            {
                m_ui.draw( "–", typRight, vy, body, theme::Mute, AlignE::RIGHT );
                m_ui.draw( "–", slowRight, vy, body, theme::Mute, AlignE::RIGHT );
                if ( now )
                {
                    // A turning arc where the verdict will be.
                    const Vector2 c  = { right - chipW * 0.5f, ry + h * 0.5f };
                    const float   at = static_cast<float>( std::fmod( m_now * 300.0, 360.0 ) );
                    DrawRing( c, chipH * 0.32f, chipH * 0.42f, at, at + 260.0f, 32, theme::Gold );
                }
            }
            if ( i + 1 < ids.size() && !( ids[ i + 1 ][ 0 ] == 'L' && !move ) )
                DrawRectangleRec( { left, ry + h - 0.5f, right - left, 1.0f }, Fade( theme::Line, 0.6f ) );
            ry += h;
        }
    }
    const float bottom = wide ? y0 + std::max( stateH, listH ) : y0 + stateH + 18.0f + listH;
    return bottom - top;
}

} // namespace app
