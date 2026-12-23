/** @file Glossary.cpp
 *  @brief „Begriffe und Regeln“ (docs/PLAN_1.4.md section 7, I3): the page under „Mehr“ with the glossary's cards in
 *         their groups, a card over any screen, and the chips that open the card of a word an explanation uses (the
 *         lesson's answer panel, the free game's tip).
 *
 *  The texts are gl.ID.name, .text, .tsr, .house and .words in assets/text (ID the card's id, e.g. "dulle"); the
 *  order, the groups and the house rules are trainer::glossary().
 *
 *  @author DokoCount
 */
#include "app/App.h"

#include <algorithm>

namespace app
{

namespace
{

/** @brief The text key of a part of a glossary card.
 *  @param[in] id the card
 *  @param[in] part "name", "text", "tsr", "house" or "words"
 *  @return the key
 */
std::string glKey( const std::string &id, const char *part )
{
    return "gl." + id + "." + part;
}

} // namespace

std::vector<std::string> App::termsIn( const std::string &text, int most )
{
    if ( m_termWords.empty() )
        for ( const trainer::GlossaryEntryT &e : trainer::glossary() )
            m_termWords.push_back( { e.m_id, trainer::splitWords( m_ui.text( glKey( e.m_id, "words" ) ) ) } );
    return trainer::findTerms( text, m_termWords, most );
}

float App::termChipsHeight( const std::vector<std::string> &terms, float width, float height ) const
{
    if ( terms.empty() )
        return 0.0f;
    int   lines = 1;
    float x     = 0.0f;
    for ( const std::string &id : terms )
    {
        const float w = m_ui.chipWidth( m_ui.text( glKey( id, "name" ) ), IconE::HELP, height );
        if ( x > 0.0f && x + w > width )
        {
            ++lines;
            x = 0.0f;
        }
        x += w + 10.0f;
    }
    return lines * ( height + 8.0f ) - 8.0f;
}

void App::termChips( const std::vector<std::string> &terms, float x0, float y0, float width, float height )
{
    float x = x0, y = y0;
    for ( const std::string &id : terms )
    {
        const std::string name = m_ui.text( glKey( id, "name" ) );
        const float       w    = m_ui.chipWidth( name, IconE::HELP, height );
        if ( x > x0 && x + w > x0 + width )
        {
            x = x0;
            y += height + 8.0f;
        }
        const Rectangle box = { x, y, w, height };
        const bool      hit = m_ui.tapped( box );
        // Under the mouse the chip lights up a little: it is a button.
        if ( m_ui.input() == InputE::MOUSE && CheckCollisionPointRec( m_ui.pointer(), box ) )
            DrawRectangleRounded( box, 1.0f, 16, Color{ 237, 187, 76, 40 } );
        m_ui.chip( x, y, name, IconE::HELP, ChipE::NEUTRAL, AlignE::LEFT, height );
        if ( hit )
        {
            m_glossaryCard  = id;
            m_glossaryFresh = true;
        }
        x += w + 10.0f;
    }
}

float App::glossaryPage( RectT page, bool wide )
{
    const float x = page.m_x, w = page.m_w, top = page.m_y;
    if ( m_ui.toolButton( { x + 26.0f, top + 28.0f }, IconE::CHEVRON_LEFT, "", false, 56.0f ) )
    {
        m_morePage   = MorePageE::MAIN;
        m_pageScroll = 0.0f;
        return 0.0f;
    }
    m_ui.draw( m_ui.text( "gl.title" ), x + 76.0f, top + 4.0f, wide ? 36.0f : 42.0f, theme::TitleGold, AlignE::LEFT,
               FontE::TITLE );
    const float sub = wide ? 17.0f : 21.0f;
    float       y   = top + ( wide ? 62.0f : 70.0f );
    y += m_ui.drawWrapped( m_ui.text( "gl.sub" ), x + 76.0f, y, w - 76.0f, sub, theme::Soft );
    y += wide ? 22.0f : 26.0f;

    // A group after the other: its heading, then its cards in rows (three in landscape, two in portrait).
    const int   perRow = wide ? 3 : 2;
    const float gap = 14.0f, h = wide ? 96.0f : 128.0f;
    const float cw  = ( w - gap * ( perRow - 1 ) ) / perRow;
    bool        first = true;
    for ( int g = 0; g < static_cast<int>( trainer::GlossaryGroupE::COUNT ); ++g )
    {
        std::vector<const trainer::GlossaryEntryT *> entries;
        for ( const trainer::GlossaryEntryT &e : trainer::glossary() )
            if ( static_cast<int>( e.m_group ) == g )
                entries.push_back( &e );
        m_ui.heading( m_ui.text( "gl.group." + std::to_string( g ) ), x, y, wide ? 16.0f : 18.0f );
        y += wide ? 28.0f : 32.0f;
        for ( size_t i = 0; i < entries.size(); ++i )
        {
            const std::string &id  = entries[ i ]->m_id;
            const Rectangle    box = { x + ( i % perRow ) * ( cw + gap ), y + ( i / perRow ) * ( h + gap ), cw, h };
            if ( first )
                m_ui.preferFocus();
            first          = false;
            const bool hit = m_ui.card( box, 18.0f, GlassE::PLAIN );
            const float pad = wide ? 18.0f : 20.0f, room = box.width - 2.0f * pad - 30.0f;
            const std::string name = m_ui.text( glKey( id, "name" ) );
            m_ui.draw( name, box.x + pad, box.y + pad - 2.0f,
                       m_ui.fitted( name, wide ? 22.0f : 26.0f, room, FontE::SEMIBOLD ), theme::Cream, AlignE::LEFT,
                       FontE::SEMIBOLD );
            drawLines( m_ui, m_ui.text( glKey( id, "text" ) ), box.x + pad, box.y + pad + ( wide ? 30.0f : 36.0f ),
                       box.width - 2.0f * pad, wide ? 15.0f : 18.0f, theme::Soft, wide ? 2 : 3 );
            m_ui.icon( IconE::CHEVRON_RIGHT, { box.x + box.width - 22.0f, box.y + pad + 10.0f }, 22.0f, theme::Soft );
            if ( hit )
            {
                m_glossaryCard  = id;
                m_glossaryFresh = true;
            }
        }
        const int rows = ( static_cast<int>( entries.size() ) + perRow - 1 ) / perRow;
        y += rows * ( h + gap ) - gap + ( wide ? 26.0f : 30.0f );
    }
    return y - top;
}

void App::glossaryCard()
{
    const trainer::GlossaryEntryT *entry = trainer::findGlossary( m_glossaryCard );
    if ( entry == nullptr )
    {
        m_glossaryCard.clear();
        return;
    }
    const std::string id    = entry->m_id;
    const bool        fresh = m_glossaryFresh; // opened this frame: the release that opened it taps nothing here
    const bool        wide  = m_ui.layer() == CanvasE::LANDSCAPE;
    const float        cw = m_ui.canvasWidth(), ch = m_ui.canvasHeight();
    const std::string  name  = m_ui.text( glKey( id, "name" ) );
    const std::string  text  = m_ui.text( glKey( id, "text" ) );
    const std::string  tsr   = m_ui.text( glKey( id, "tsr" ) );
    const std::string  house = entry->m_house == trainer::HouseRuleE::NONE ? std::string()
                                                                          : m_ui.text( glKey( id, "house" ) );
    // The house rule's state in the settings: the rules the lessons and the free game use now.
    const doko::RulesT &rules = m_progress.m_rules;
    bool                on    = false;
    switch ( entry->m_house )
    {
    case trainer::HouseRuleE::NONE: break;
    case trainer::HouseRuleE::TEN: on = rules.m_secondTenBeatsFirst; break;
    case trainer::HouseRuleE::SWINES: on = rules.m_swines; break;
    case trainer::HouseRuleE::NINES: on = !rules.m_nines; break;
    case trainer::HouseRuleE::CAUGHT: on = rules.m_karlchenCaught; break;
    case trainer::HouseRuleE::HYPER: on = rules.m_swines && rules.m_hyper; break;
    case trainer::HouseRuleE::DUTY: on = rules.m_duty; break;
    case trainer::HouseRuleE::POVERTY: on = rules.m_poverty; break;
    }
    // The cards of the words the text uses, itself left out.
    std::vector<std::string> related = termsIn( text + " " + house, 8 );
    related.erase( std::remove( related.begin(), related.end(), id ), related.end() );
    if ( related.size() > 4 )
        related.resize( 4 );

    // The sizes: the text shrinks a little when the card would not fit the screen.
    const float pad = wide ? 32.0f : 40.0f, bw = wide ? 680.0f : 660.0f, inner = bw - 2.0f * pad;
    const float headSize = wide ? 15.0f : 18.0f, titleSize = wide ? 34.0f : 42.0f, small = wide ? 17.0f : 21.0f;
    const float chipH = wide ? 40.0f : 48.0f, pillH = wide ? 56.0f : 72.0f;
    float       body  = ( wide ? 20.0f : 25.0f ) * m_ui.textScale();
    auto height = [&]( float size )
    {
        float hh = pad + headSize + 12.0f + titleSize * 1.2f + 12.0f + m_ui.measureWrapped( text, inner, size ) +
                   16.0f + m_ui.measureWrapped( tsr, inner - 34.0f, small ) + 16.0f;
        if ( !house.empty() )
            hh += chipH * 0.8f + 10.0f + m_ui.measureWrapped( house, inner, small ) + 16.0f;
        if ( !related.empty() )
            hh += headSize + 10.0f + termChipsHeight( related, inner, chipH ) + 18.0f;
        return hh + pillH + pad;
    };
    const float most = ch - ( wide ? 40.0f : 80.0f );
    while ( height( body ) > most && body > ( wide ? 15.0f : 19.0f ) )
        body -= 1.0f;
    const float bh = std::min( most, height( body ) );

    DrawRectangleRec( { 0, 0, cw, ch }, Fade( BLACK, 0.55f ) );
    const Rectangle box = { ( cw - bw ) * 0.5f, ( ch - bh ) * 0.5f, bw, bh };
    m_ui.shadow( box, 26.0f, 30.0f, 0.55f, 12.0f );
    m_ui.fillRounded( box, 26.0f, Fade( theme::FeltDeep, 0.97f ), Fade( theme::FeltDark, 0.98f ) );
    m_ui.glass( box, 26.0f, GlassE::FLOATING );
    const float x = box.x + pad;
    float       y = box.y + pad;
    const std::string group = m_ui.text( "gl.group." + std::to_string( static_cast<int>( entry->m_group ) ) );
    m_ui.heading( m_ui.text( "gl.card", { group } ), x, y, headSize, theme::GoldText );
    y += headSize + 12.0f;
    m_ui.draw( name, x, y, m_ui.fitted( name, titleSize, inner, FontE::TITLE ), theme::TitleGold, AlignE::LEFT,
               FontE::TITLE );
    y += titleSize * 1.2f + 12.0f;
    y += m_ui.drawWrapped( text, x, y, inner, body, theme::Cream ) + 16.0f;
    // Where it stands in the TSR (or that it is no rule of them).
    m_ui.icon( IconE::BOOK, { x + 12.0f, y + small * 0.6f }, small * 1.3f, theme::GoldText );
    y += m_ui.drawWrapped( tsr, x + 34.0f, y, inner - 34.0f, small, theme::Soft ) + 16.0f;
    if ( !house.empty() )
    {
        m_ui.chip( x, y, m_ui.text( on ? "gl.house.on" : "gl.house.off" ), on ? IconE::CHECK : IconE::MINUS,
                   on ? ChipE::GOLDEN : ChipE::NEUTRAL, AlignE::LEFT, chipH * 0.8f );
        y += chipH * 0.8f + 10.0f;
        y += m_ui.drawWrapped( house, x, y, inner, small, theme::Soft ) + 16.0f;
    }
    if ( !related.empty() )
    {
        m_ui.heading( m_ui.text( "gl.related" ), x, y, headSize );
        y += headSize + 10.0f;
        termChips( related, x, y, inner, chipH );
        if ( fresh )
            m_glossaryCard = id;
    }
    m_ui.preferFocus();
    const bool close = m_ui.pill( { x, box.y + bh - pad - pillH, inner, pillH }, m_ui.text( "gl.close" ),
                                  PillE::PRIMARY, IconE::CHECK ) &&
                       !fresh;
    // A tap beside the card closes it, like „Schließen“ (not the tap that opened it).
    const bool beside = !fresh && !m_glossaryFresh && m_ui.pointerReleased() && !m_ui.dragged() &&
                        !CheckCollisionPointRec( m_ui.pressPoint(), box ) &&
                        !CheckCollisionPointRec( m_ui.pointer(), box );
    if ( wide && m_ui.hintsShown() )
    {
        DrawRectangleRec( { 0, ch - HintH, cw, HintH }, theme::FeltDeep );
        m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "gl.close" ) },
                         { {}, { m_ui.text( "key.arrows" ) }, m_ui.text( "hint.move" ) },
                         { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "gl.close" ) } } );
    }
    // A chip of a related word opens its card instead (the next frame shows it).
    const bool other = m_glossaryCard != id;
    m_glossaryFresh  = false;
    if ( ( close || beside ) && !other )
        m_glossaryCard.clear();
}

} // namespace app
