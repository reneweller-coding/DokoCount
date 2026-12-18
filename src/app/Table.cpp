/** @file Table.cpp
 *  @brief The table of a session: steps, tricks around the seats, the hand, a played game, the input, the
 *         recount, and the texts of questions and answers.
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include "trainer_core/Play.h"

#include "doko_core/Bot.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace app
{

namespace
{

constexpr float TableTop    = 110.0f;  ///< the top of the table area
constexpr float TableBottom = 700.0f;  ///< its bottom
constexpr float TrickW      = 120.0f;  ///< a card of a trick
constexpr float HandY       = 720.0f;  ///< the hand while playing

/** @brief The order a hand is shown in: as dealt, or in a game's order (trumps first, strongest left, then Kreuz,
 *         Pik, Herz and Karo; the Füchse on top when the player holds the Schweine).
 *  @param[in] cards the cards
 *  @param[in] game the game, or nullptr for the order as dealt
 *  @return the indices into cards from left to right
 */
std::vector<size_t> handOrder( const std::vector<doko::Card> &cards, const doko::Game *game )
{
    std::vector<size_t> order( cards.size() );
    for ( size_t i = 0; i < order.size(); ++i )
        order[ i ] = i;
    if ( !game )
        return order;
    const doko::GameTypeE type   = game->type();
    const doko::Card      fox    = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
    const bool            swines = game->swinesSeat() == 0 && doko::isTrump( fox, type );
    auto                  rank   = [&]( doko::Card c )
    {
        const int group = doko::followGroup( c, type );
        const int top   = swines && c == fox ? 1000 : doko::strength( c, type );
        return ( group == doko::TrumpGroup ? 0 : 1 + group ) * 10000 - top;
    };
    std::stable_sort( order.begin(), order.end(),
                      [&]( size_t a, size_t b ) { return rank( cards[ a ] ) < rank( cards[ b ] ); } );
    return order;
}

} // namespace

std::string App::cardName( doko::Card card ) const
{
    return m_ui.text( "card.name", { m_ui.text( "suit." + std::to_string( static_cast<int>( card.m_suit ) ) ),
                                     m_ui.text( "rank." + std::to_string( static_cast<int>( card.m_rank ) ) ) } );
}

std::string App::argText( const std::string &arg ) const
{
    if ( arg.rfind( "party.", 0 ) == 0 || arg.rfind( "seat.", 0 ) == 0 || arg.rfind( "suit.", 0 ) == 0 ||
         arg.rfind( "run.", 0 ) == 0 )
        return m_ui.text( arg );
    if ( arg.rfind( "card.", 0 ) == 0 )
        if ( const std::optional<doko::Card> c = doko::parseCard( arg.substr( 5 ) ) )
            return cardName( *c );
    return arg;
}

std::string App::promptText( const trainer::QuestionT &q ) const
{
    if ( q.m_prompt == "q.group_count" )
        return m_ui.text( "q.group_count." + std::to_string( q.m_param ) );
    std::vector<std::string> args;
    for ( const std::string &a : q.m_promptArgs )
        args.push_back( argText( a ) );
    if ( args.empty() )
        args.push_back( q.m_prompt == "q.suit_out" || q.m_prompt == "q.void"
                            ? m_ui.text( "suit." + std::to_string( q.m_param ) )
                            : m_ui.text( "party." + std::to_string( q.m_param ) ) );
    return m_ui.text( q.m_prompt, args );
}

std::string App::answerText( const trainer::QuestionT &q, int value ) const
{
    if ( q.m_kind == trainer::AnswerE::NUMBER )
        return std::to_string( value );
    auto label = [&]( const std::string &choice )
    {
        if ( const std::optional<doko::Card> c = doko::parseCard( choice ) )
            return cardName( *c );
        return m_ui.text( choice );
    };
    if ( q.m_kind == trainer::AnswerE::GRID )
    {
        std::string out;
        for ( size_t i = 0; i < q.m_choices.size(); ++i )
            if ( ( value >> i ) & 1 )
                out += ( out.empty() ? "" : ", " ) + label( q.m_choices[ i ] );
        return out.empty() ? "–" : out;
    }
    if ( q.m_grade == trainer::GradeE::SET )
    {
        // Several choices count: name them all.
        std::string out;
        for ( size_t i = 0; i < q.m_choices.size(); ++i )
            if ( ( value >> i ) & 1 )
                out += ( out.empty() ? "" : " " + m_ui.text( "ui.or" ) + " " ) + label( q.m_choices[ i ] );
        return out.empty() ? "–" : out;
    }
    if ( value < 0 || value >= static_cast<int>( q.m_choices.size() ) )
        return std::to_string( value );
    return label( q.m_choices[ value ] );
}

std::vector<Rectangle> App::cardBoxes( int count ) const
{
    std::vector<Rectangle> boxes;
    if ( count <= 0 )
        return boxes;
    const float w     = count == 1 ? 250.0f : count == 2 ? 230.0f : 156.0f;
    const float h     = w * CardRatio;
    const float gap   = count <= 2 ? 40.0f : 12.0f;
    const float total = count * w + ( count - 1 ) * gap;
    const float y     = TableTop + ( TableBottom - TableTop - h ) * 0.4f;
    for ( int i = 0; i < count; ++i )
        boxes.push_back( { ( CanvasW - total ) * 0.5f + i * ( w + gap ), y, w, h } );
    return boxes;
}

void App::drawSeats( bool parties )
{
    const trainer::TaskT &t   = m_session.m_task;
    int                   re  = 0;
    for ( const int p : t.m_parties )
        re += p == 0 ? 1 : 0;
    for ( int seat = 0; seat < doko::PlayerCount; ++seat )
    {
        const auto [ at, align ] = labelPlace( seat );
        std::string label        = m_ui.text( "seat." + std::to_string( seat ) );
        Color       colour       = colours::Light;
        if ( parties )
        {
            label += " · " + m_ui.text( "party." + std::to_string( t.m_parties[ seat ] ) );
            colour = t.m_countedSeats[ seat ] ? colours::Gold : colours::Light;
        }
        m_ui.draw( label, at.x, at.y, 26.0f, colour, align );
    }
    if ( parties && re == 1 )
        for ( int seat = 0; seat < doko::PlayerCount; ++seat )
            if ( t.m_parties[ seat ] == 0 )
                m_ui.draw( m_ui.text( "ui.solo", { m_ui.text( "seat." + std::to_string( seat ) ) } ), CanvasW * 0.5f,
                           TableTop + 2.0f, 26.0f, colours::Gold, AlignE::CENTRE );
    if ( !parties && ( t.m_type == trainer::TaskTypeE::WATCH_GAME ) && !m_session.m_revealed )
        m_ui.draw( m_ui.text( "ui.parties_hidden" ), CanvasW * 0.5f, TableTop + 2.0f, 24.0f, colours::Soft, AlignE::CENTRE );
}

void App::drawTrick( const std::vector<doko::Card> &trick, int leader, int count, int winner, bool counted )
{
    for ( int i = 0; i < count && i < static_cast<int>( trick.size() ); ++i )
    {
        const int     seat = ( leader + i ) % doko::PlayerCount;
        const Vector2 at   = trickPlace( seat );
        const Rectangle box = { at.x, at.y, TrickW, TrickW * CardRatio };
        m_ui.drawCard( trick[ i ], box );
        if ( seat == winner )
            DrawRectangleRoundedLinesEx( { box.x - 4, box.y - 4, box.width + 8, box.height + 8 }, 0.1f, 6, 4.0f,
                                         counted ? colours::Gold : colours::Soft );
    }
}

int App::drawHand( const std::vector<doko::Card> &cards, float y, float width, const std::vector<doko::Card> &legal,
                   const std::vector<bool> &raised, const doko::Game *game, std::vector<Rectangle> *boxes, int pick )
{
    if ( boxes )
        boxes->assign( cards.size(), Rectangle{} );
    if ( cards.empty() )
        return -1;
    // The order on screen; the indices stay those of cards.
    const std::vector<size_t> order = handOrder( cards, game );
    const float span = CanvasW - 40.0f - width;
    const float step = cards.size() > 1 ? std::min( width + 6.0f, span / ( cards.size() - 1 ) ) : 0.0f;
    const float left = ( CanvasW - ( step * ( cards.size() - 1 ) + width ) ) * 0.5f;
    int         hit  = -1;
    // A raised card stays below the cut of the split landscape view.
    const float raise = m_ui.split() && y > SplitAt ? std::min( 26.0f, y - SplitAt ) : 26.0f;
    for ( size_t at = 0; at < cards.size(); ++at )
    {
        const size_t i    = order[ at ];
        const bool   lift = i < raised.size() && raised[ i ];
        const bool   ok   = std::find( legal.begin(), legal.end(), cards[ i ] ) != legal.end();
        Rectangle    box  = { left + at * step, y - ( lift ? raise : 0.0f ), width, width * CardRatio };
        // The visible strip of an overlapped card is what a tap hits; the gamepad goes along the cards to play.
        Rectangle hitBox = box;
        if ( at + 1 < cards.size() )
            hitBox.width = step;
        const TargetE kind = pick == 2 || ( pick == 1 && ok ) ? TargetE::CARD : TargetE::NONE;
        if ( m_ui.tapped( hitBox, kind ) )
            hit = static_cast<int>( i );
        const bool cursor = kind == TargetE::CARD && m_ui.focused();
        // The cursor's card is raised a bit; its ring, too, stays below the cut of the split view.
        if ( cursor && !lift )
            box.y -= raise;
        if ( cursor && m_ui.split() && y > SplitAt )
            box.y = std::max( box.y, SplitAt + 8.0f );
        m_ui.drawCard( cards[ i ], box, legal.empty() || ok ? WHITE : Color{ 150, 150, 150, 255 } );
        if ( cursor )
            DrawRectangleRoundedLinesEx( { box.x - 3, box.y - 3, box.width + 6, box.height + 6 }, 0.12f, 6, 4.0f,
                                         colours::Gold );
        if ( boxes )
            ( *boxes )[ i ] = box;
    }
    return hit;
}

int App::drawTable()
{
    SessionT             &s = m_session;
    const trainer::TaskT &t = s.m_task;
    if ( s.m_step >= static_cast<int>( t.m_steps.size() ) )
        return -1;
    const trainer::StepT &step   = t.m_steps[ s.m_step ];
    int                   result = -1;

    switch ( step.m_kind )
    {
    case trainer::StepKindE::CARDS:
    {
        const auto boxes = cardBoxes( static_cast<int>( step.m_cards.size() ) );
        for ( size_t i = 0; i < step.m_cards.size(); ++i )
        {
            m_ui.drawCard( step.m_cards[ i ], boxes[ i ] );
            if ( m_ui.tapped( boxes[ i ] ) )
                result = static_cast<int>( i );
        }
        if ( step.m_cards.empty() )
            for ( int i = 0; i < 5; ++i )
                m_ui.drawBack( { 250.0f + i * 22.0f, 230.0f + i * 6.0f, 170.0f, 170.0f * CardRatio } );
        if ( t.m_type == trainer::TaskTypeE::PLACEMENT && step.m_counted && s.m_phase == PhaseE::SHOW )
        {
            m_ui.draw( m_ui.text( "ui.tap_trick" ), CanvasW * 0.5f, TableBottom - 44.0f, 32.0f, colours::Light, AlignE::CENTRE );
            if ( !boxes.empty() && m_ui.tapped( { boxes.front().x, boxes.front().y, boxes.back().x + boxes.back().width - boxes.front().x, boxes.front().height } ) )
                result = doko::PlayerCount;
        }
        break;
    }
    case trainer::StepKindE::TRICK:
    {
        const bool parties = s.m_revealed && t.m_type != trainer::TaskTypeE::RUNNING_SUM &&
                             t.m_type != trainer::TaskTypeE::CARD_TRACK && t.m_type != trainer::TaskTypeE::PARTY_SIGNS &&
                             t.m_type != trainer::TaskTypeE::PARTY_BETS && t.m_type != trainer::TaskTypeE::DECISION &&
                             t.m_type != trainer::TaskTypeE::PLACEMENT;
        const bool decision = t.m_type == trainer::TaskTypeE::DECISION;
        drawSeats( parties || decision );
        drawTrick( step.m_cards, step.m_leader, 4, step.m_winner, step.m_showSide && step.m_counted );
        if ( s.m_phase == PhaseE::SHOW && t.m_tempoMs == 0 )
            m_ui.draw( m_ui.text( "ui.tap_trick" ), CanvasW * 0.5f, TableBottom - 40.0f, 30.0f, colours::Light,
                       AlignE::CENTRE );
        // The placement's last part: say what to count before the tricks come.
        if ( t.m_type == trainer::TaskTypeE::PLACEMENT && s.m_phase == PhaseE::SHOW )
            m_ui.drawWrapped( m_ui.text( "ui.placement_count" ), CanvasW * 0.5f, TableBottom + 30.0f, CanvasW - 80.0f,
                              30.0f, colours::Gold, AlignE::CENTRE );
        if ( m_ui.tapped( { 60.0f, 120.0f, CanvasW - 120.0f, 500.0f } ) )
            result = doko::PlayerCount;
        break;
    }
    case trainer::StepKindE::HAND:
    {
        m_ui.draw( m_ui.text( "ui.hand" ), CanvasW * 0.5f, 200.0f, 34.0f, colours::Light, AlignE::CENTRE );
        // Sorted as in a normal game: trumps first, then Kreuz, Pik, Herz (only the own hand matters for that).
        const doko::Game sorter( t.m_rules, { step.m_cards, {}, {}, {} }, 0 );
        drawHand( step.m_cards, 280.0f, 110.0f, {}, {}, &sorter );
        if ( t.m_type == trainer::TaskTypeE::SUIT_RUN )
            drawRunFacts( step );
        else if ( !step.m_text.empty() )
        {
            std::vector<std::string> args;
            for ( const std::string &a : step.m_args )
                args.push_back( argText( a ) );
            m_ui.drawWrapped( m_ui.text( step.m_text, args ), CanvasW * 0.5f, 490.0f, CanvasW - 80.0f, 30.0f,
                              colours::Gold, AlignE::CENTRE );
        }
        break;
    }
    case trainer::StepKindE::SITUATION:
    {
        std::vector<std::string> args;
        for ( const std::string &a : step.m_args )
            args.push_back( argText( a ) );
        const auto boxes = cardBoxes( static_cast<int>( step.m_cards.size() ) );
        for ( size_t i = 0; i < step.m_cards.size(); ++i )
            m_ui.drawCard( step.m_cards[ i ], boxes[ i ] );
        m_ui.drawWrapped( m_ui.text( step.m_text, args ), CanvasW * 0.5f, step.m_cards.empty() ? 300.0f : 560.0f,
                          CanvasW - 80.0f, 34.0f, colours::Light, AlignE::CENTRE );
        break;
    }
    }

    // The own hand beside the tricks (cards and partner lessons), without the cards already played.
    if ( step.m_kind == trainer::StepKindE::TRICK && !t.m_hand.empty() )
    {
        std::vector<doko::Card> left = t.m_hand;
        for ( int i = 0; i <= s.m_step; ++i )
        {
            const trainer::StepT &st = t.m_steps[ i ];
            if ( st.m_kind != trainer::StepKindE::TRICK )
                continue;
            for ( size_t k = 0; k < st.m_cards.size(); ++k )
                if ( ( st.m_leader + static_cast<int>( k ) ) % doko::PlayerCount == 0 )
                {
                    const auto it = std::find( left.begin(), left.end(), st.m_cards[ k ] );
                    if ( it != left.end() )
                        left.erase( it );
                }
        }
        drawHand( left, 610.0f, 52.0f, {} );
    }

    // The pile of turned tricks (running totals).
    if ( s.m_pile > 0 && t.m_type == trainer::TaskTypeE::RUNNING_SUM )
    {
        for ( int i = 0; i < std::min( s.m_pile, 6 ); ++i )
            m_ui.drawBack( { 600.0f + i * 3.0f, 470.0f - i * 4.0f, 90.0f, 90.0f * CardRatio } );
        m_ui.draw( m_ui.text( "ui.pile", { std::to_string( s.m_pile ) } ), CanvasW - 20.0f, 628.0f, 22.0f,
                   colours::Soft, AlignE::RIGHT ); // under the stack, clear of the hint at the foot
    }

    // Aids: the value table (A1), the trump strip (K1, B1).
    if ( t.m_showTable && t.m_lesson == "A1" )
        m_ui.draw( m_ui.text( "ui.table" ), CanvasW * 0.5f, TableBottom - 30.0f, 30.0f, colours::Gold, AlignE::CENTRE );
    if ( t.m_showTable && ( t.m_lesson == "K1" || t.m_lesson == "B1" ) )
    {
        m_ui.draw( m_ui.text( "ui.trumps" ), 30.0f, TableBottom - 130.0f, 24.0f, colours::Soft );
        const std::vector<doko::Card> order = doko::trumpOrder( doko::GameTypeE::NORMAL, t.m_rules );
        const float                   w     = std::min( 60.0f, ( CanvasW - 60.0f ) / order.size() - 4.0f );
        for ( size_t i = 0; i < order.size(); ++i )
            m_ui.drawCorner( order[ i ], { 30.0f + i * ( w + 4.0f ), TableBottom - 96.0f, w, w * 1.6f } );
    }
    return result;
}

void App::drawRunFacts( const trainer::StepT &step )
{
    // m_args: the suit's text key, the codes of its cards played, the voids ("seat:group ..."), the tricks played.
    if ( step.m_args.size() < 4 )
        return;
    const std::string suit = argText( step.m_args[ 0 ] );
    if ( step.m_text == "run.fresh" )
    {
        m_ui.drawWrapped( m_ui.text( "run.fresh", { suit } ), CanvasW * 0.5f, 490.0f, CanvasW - 80.0f, 30.0f,
                          colours::Gold, AlignE::CENTRE );
        return;
    }
    const std::vector<doko::Card> run = doko::parseCards( step.m_args[ 1 ] );
    m_ui.draw( m_ui.text( "run.facts", { step.m_args[ 3 ], suit } ) + ( run.empty() ? " " + m_ui.text( "run.none" ) : "" ),
               40.0f, 470.0f, 28.0f, colours::Gold );
    for ( size_t i = 0; i < run.size(); ++i )
        m_ui.drawCorner( run[ i ], { 40.0f + i * 56.0f, 508.0f, 50.0f, 80.0f } );
    std::string voids;
    for ( size_t at = 0; at < step.m_args[ 2 ].size(); at += 4 )
    {
        // "s:g" pairs, separated by spaces.
        const std::string seat  = "seat." + step.m_args[ 2 ].substr( at, 1 );
        const std::string group = "suit." + step.m_args[ 2 ].substr( at + 2, 1 );
        voids += ( voids.empty() ? "" : " · " ) + m_ui.text( "run.void", { m_ui.text( seat ), m_ui.text( group ) } );
    }
    m_ui.drawWrapped( voids.empty() ? m_ui.text( "run.no_void" ) : voids, 40.0f, run.empty() ? 510.0f : 600.0f,
                      CanvasW - 80.0f, 28.0f, colours::Light );
}

void App::drawInput()
{
    SessionT                 &s    = m_session;
    const trainer::QuestionT &q    = s.m_task.m_questions[ s.m_question ];
    const float               top  = s.m_game ? 120.0f : 720.0f;
    // The placement's card values count only when quick (trainer::PlacementSeconds): say so.
    const bool  fast = s.m_task.m_type == trainer::TaskTypeE::PLACEMENT && q.m_prompt == "q.card_value";
    const float used = m_ui.drawWrapped( fast ? m_ui.text( "q.card_value_fast" ) : promptText( q ), CanvasW * 0.5f, top,
                                         CanvasW - 60.0f, 38.0f,
                                                       colours::Light, AlignE::CENTRE );
    const float               y0   = std::max( top + used + 20.0f, s.m_game ? 260.0f : 810.0f );

    if ( q.m_kind == trainer::AnswerE::GRID )
    {
        const bool cards = !q.m_choices.empty() && doko::parseCard( q.m_choices[ 0 ] ).has_value();
        for ( size_t i = 0; i < q.m_choices.size(); ++i )
        {
            const bool on = ( s.m_mask >> i ) & 1;
            Rectangle  box;
            if ( cards )
            {
                const int perRow = 5;
                box              = { 40.0f + ( i % perRow ) * 130.0f, y0 + ( i / perRow ) * 190.0f, 110.0f, 170.0f };
                m_ui.drawCard( *doko::parseCard( q.m_choices[ i ] ), box, on ? WHITE : Color{ 140, 140, 140, 255 } );
                if ( on )
                    DrawRectangleRoundedLinesEx( box, 0.1f, 6, 5.0f, colours::Gold );
                if ( m_ui.tapped( box ) )
                    s.m_mask ^= 1 << i;
            }
            else
            {
                box = { 60.0f, y0 + i * 96.0f, CanvasW - 120.0f, 82.0f };
                if ( m_ui.button( box, m_ui.text( q.m_choices[ i ] ), 36.0f, true, on ? colours::Gold : colours::Paper ) )
                    s.m_mask ^= 1 << i;
            }
        }
        if ( m_ui.button( { 160.0f, 1130.0f, 400.0f, 90.0f }, m_ui.text( "ui.ok" ), 40.0f, true, colours::Gold ) )
            answer( s.m_mask );
        return;
    }

    if ( q.m_kind == trainer::AnswerE::CHOICE )
    {
        const bool cards = !q.m_choices.empty() && doko::parseCard( q.m_choices[ 0 ] ).has_value();
        if ( cards && !s.m_game )
        {
            const trainer::StepT &step  = s.m_task.m_steps[ s.m_step ];
            const auto            boxes = cardBoxes( static_cast<int>( step.m_cards.size() ) );
            for ( size_t i = 0; i < boxes.size(); ++i )
                if ( m_ui.tapped( boxes[ i ] ) )
                {
                    answer( static_cast<int>( i ) );
                    return;
                }
            return;
        }
        const float h   = q.m_choices.size() > 4 ? 70.0f : 84.0f;
        const float gap = q.m_choices.size() > 4 ? 10.0f : 16.0f;
        for ( size_t i = 0; i < q.m_choices.size(); ++i )
            if ( m_ui.button( { 60.0f, y0 + i * ( h + gap ), CanvasW - 120.0f, h }, m_ui.text( q.m_choices[ i ] ), 36.0f ) )
            {
                answer( static_cast<int>( i ) );
                return;
            }
        return;
    }

    // The number pad, and the keyboard on Windows.
    const float padTop = std::max( y0, 815.0f );
    DrawRectangleRounded( { 200.0f, padTop, 320.0f, 84.0f }, 0.2f, 8, colours::Paper );
    m_ui.draw( s.m_entry.empty() ? "_" : s.m_entry, CanvasW * 0.5f, padTop + 10.0f, 60.0f, colours::Ink, AlignE::CENTRE );
    const char *keys[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "<", "0", "OK" };
    for ( int i = 0; i < 12; ++i )
    {
        const Rectangle box = { 40.0f + ( i % 3 ) * 220.0f, padTop + 100.0f + ( i / 3 ) * 82.0f, 200.0f, 70.0f };
        const bool      ok  = i == 11;
        if ( m_ui.button( box, keys[ i ], 42.0f, !ok || !s.m_entry.empty(), ok ? colours::Gold : colours::Paper ) )
        {
            if ( ok )
            {
                answer( std::stoi( s.m_entry ) );
                return;
            }
            if ( i == 9 )
            {
                if ( !s.m_entry.empty() )
                    s.m_entry.pop_back();
            }
            else if ( s.m_entry.size() < 3 )
                s.m_entry += keys[ i ];
        }
    }
    for ( int c = GetCharPressed(); c > 0; c = GetCharPressed() )
        if ( c >= '0' && c <= '9' && s.m_entry.size() < 3 )
            s.m_entry += static_cast<char>( c );
    if ( IsKeyPressed( KEY_BACKSPACE ) && !s.m_entry.empty() )
        s.m_entry.pop_back();
    if ( ( IsKeyPressed( KEY_ENTER ) || IsKeyPressed( KEY_KP_ENTER ) ) && !s.m_entry.empty() )
        answer( std::stoi( s.m_entry ) );
}

void App::playFrame()
{
    SessionT       &s       = m_session;
    doko::Game     &g       = *s.m_game;
    trainer::TaskT &t       = s.m_task;
    // --screen holdask and holdplay hold the autoplay at a question and at the player's card (the gamepad's pictures).
    const bool held = ( m_options.m_screen == "holdask" && s.m_phase == PhaseE::ASK ) ||
                      ( m_options.m_screen == "holdplay" && s.m_phase == PhaseE::PLAY );
    const bool      autoNow = m_options.m_autoplay && m_now > m_autoAt && !held;
    const doko::PartyView view( g, 0 );

    // The seats with what is known of their parties.
    for ( int seat = 0; seat < doko::PlayerCount; ++seat )
    {
        const auto [ at, align ] = labelPlace( seat );
        std::string label        = m_ui.text( "seat." + std::to_string( seat ) );
        if ( view.partyOf( seat ).has_value() )
            label += " · " + m_ui.text( "party." + std::to_string( static_cast<int>( *view.partyOf( seat ) ) ) );
        if ( s.m_phase == PhaseE::PLAY )
            m_ui.draw( label, at.x, at.y, 26.0f, seat == g.toPlay() && !g.isOver() ? colours::Gold : colours::Light, align );
    }

    if ( s.m_phase == PhaseE::ASK )
    {
        if ( autoNow )
        {
            m_autoAt = m_now + pause( 0.03, 1.5 );
            const trainer::QuestionT &q = t.m_questions[ s.m_question ];
            answer( !fast() || GetRandomValue( 0, 9 ) < 9 ? q.m_answer : q.m_answer + 1 );
            return;
        }
        drawInput();
        return;
    }
    if ( s.m_phase == PhaseE::FEEDBACK )
    {
        const trainer::QuestionT &q = t.m_questions[ s.m_question ];
        m_ui.draw( s.m_lastRight ? m_ui.text( q.m_grade == trainer::GradeE::EXACT ? "ui.right" : "ui.near" )
                                 : m_ui.text( "ui.answer", { answerText( q, q.m_answer ) } ),
                   CanvasW * 0.5f, 300.0f, s.m_lastRight ? 56.0f : 40.0f, s.m_lastRight ? colours::Good : colours::Bad,
                   AlignE::CENTRE );
        if ( !s.m_explain.empty() )
            m_ui.drawWrapped( s.m_explain, CanvasW * 0.5f, 400.0f, CanvasW - 80.0f, 30.0f, colours::Light, AlignE::CENTRE );
        const bool quick = s.m_lastRight && m_now - s.m_shownAt > ( fast() ? 0.03 : 0.7 );
        if ( quick || m_ui.button( { 160.0f, 1130.0f, 400.0f, 90.0f }, m_ui.text( "ui.continue" ), 40.0f ) || autoNow )
        {
            m_autoAt = m_now + pause( 0.03, 1.6 );
            ++s.m_question;
            s.m_phase = PhaseE::PLAY;
            if ( g.isOver() && s.m_question >= static_cast<int>( t.m_questions.size() ) )
                finishTask();
        }
        return;
    }

    // A question due now: after its trick, read its answer from the game.
    const bool showingLast = s.m_lastTrick && m_now < s.m_lastUntil;
    if ( !showingLast && s.m_question < static_cast<int>( t.m_questions.size() ) &&
         t.m_questions[ s.m_question ].m_afterStep < g.trickIndex() )
    {
        trainer::QuestionT &q = t.m_questions[ s.m_question ];
        q.m_answer            = trainer::computeAnswer( q, g );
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

    // The trick on the table, or the one just finished.
    if ( showingLast )
        drawTrick( { s.m_lastTrick->m_cards.begin(), s.m_lastTrick->m_cards.end() }, s.m_lastTrick->m_leader, 4,
                   s.m_lastTrick->m_winner, false );
    else
        drawTrick( { g.current().m_cards.begin(), g.current().m_cards.end() }, g.current().m_leader, g.current().m_played,
                   -1, false );

    // Aids (stage 7): both parties' points, then only the last trick.
    if ( t.m_aids >= 2 )
        m_ui.draw( m_ui.text( "ui.points_both", { std::to_string( g.pointsOf( g.partyOf( 0 ) ) ),
                                                  std::to_string( g.pointsOf( doko::other( g.partyOf( 0 ) ) ) ) } ),
                   CanvasW * 0.5f, 640.0f, 30.0f, colours::Gold, AlignE::CENTRE );
    else if ( t.m_aids == 1 && !g.tricks().empty() )
        m_ui.draw( m_ui.text( "ui.last_trick", { std::to_string( g.tricks().back().points() ) } ), CanvasW * 0.5f, 640.0f,
                   28.0f, colours::Soft, AlignE::CENTRE );

    // The hand.
    const bool             mine  = g.toPlay() == 0 && !showingLast && !g.isOver();
    const std::vector<doko::Card> legal = mine ? g.legal() : std::vector<doko::Card>();
    std::vector<bool>     &raised = s.m_widget.m_raised;
    raised.resize( g.hand( 0 ).size(), false );
    const int hit = drawHand( g.hand( 0 ), HandY, 100.0f, legal, raised, &g, nullptr, s.m_widget.m_markMode ? 2 : 1 );
    if ( mine )
        m_ui.draw( m_ui.text( "ui.your_turn" ), CanvasW * 0.5f, 900.0f, 30.0f, colours::Light, AlignE::CENTRE );
    drawWidget();

    // Re or Kontra.
    const std::string callName = m_ui.text( "party." + std::to_string( static_cast<int>( g.partyOf( 0 ) ) ) );
    if ( g.mayCall( 0, doko::CallE::PARTY ) &&
         m_ui.button( { 60.0f, 960.0f, 280.0f, 80.0f }, m_ui.text( "ui.call", { callName } ), 32.0f ) )
        g.call( 0, doko::CallE::PARTY );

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
        }
        if ( !play )
            return;
        g.play( card );
        m_ui.soundCard();
        m_autoAt = m_now + pause( 0.02, 1.6 );
    }
    else if ( m_now >= s.m_botAt || fast() )
    {
        doko::Rng rng( t.m_dealSeed + static_cast<std::uint64_t>( g.trickIndex() * 4 + g.current().m_played ) );
        doko::botCalls( g, doko::BotStyleT(), rng );
        g.play( doko::botCard( g, doko::BotStyleT(), rng ) );
        m_ui.soundCard();
    }
    else
        return;
    s.m_botAt = m_now + pause( 0.5, 1.0 );
    if ( g.current().m_played == 0 )
    {
        s.m_lastTrick = g.tricks().back();
        s.m_lastUntil = m_now + ( fast() ? 0.0 : 1.1 );
        widgetTrick( trainer::StepT{ trainer::StepKindE::TRICK,
                                     { s.m_lastTrick->m_cards.begin(), s.m_lastTrick->m_cards.end() },
                                     s.m_lastTrick->m_leader, s.m_lastTrick->m_winner } );
    }
}

void App::drawRecount()
{
    SessionT             &s = m_session;
    const trainer::TaskT &t = s.m_task;
    std::string           who = t.m_type == trainer::TaskTypeE::RUNNING_SUM ? m_ui.text( "seat.0" )
                                : t.m_type == trainer::TaskTypeE::SIDE_SUM  ? m_ui.text( "seat.0" ) + " + " + m_ui.text( "seat.2" )
                                                                            : m_ui.text( "party." + std::to_string( t.m_counted ) );
    m_ui.draw( m_ui.text( "ui.recount.title", { who } ), CanvasW * 0.5f, 110.0f, 32.0f, colours::Gold, AlignE::CENTRE );
    const int upTo = std::min( t.m_questions[ s.m_question ].m_afterStep, static_cast<int>( t.m_steps.size() ) - 1 );
    int       sum  = 0;
    float     y    = 160.0f;
    for ( int i = 0; i <= upTo; ++i )
    {
        const trainer::StepT &st = t.m_steps[ i ];
        if ( st.m_cards.size() < 2 )
            continue;
        const int value = doko::points( st.m_cards );
        if ( st.m_counted )
            sum += value;
        for ( size_t k = 0; k < st.m_cards.size(); ++k )
            m_ui.drawCard( st.m_cards[ k ], { 40.0f + k * 46.0f, y, 42.0f, 42.0f * CardRatio },
                           st.m_counted ? WHITE : Color{ 130, 130, 130, 255 } );
        m_ui.draw( std::to_string( value ), 300.0f, y + 14.0f, 34.0f, st.m_counted ? colours::Light : colours::Soft );
        m_ui.draw( st.m_counted ? "= " + std::to_string( sum ) : "–", 420.0f, y + 14.0f, 34.0f,
                   st.m_counted ? colours::Gold : colours::Soft );
        y += 74.0f;
    }
    if ( m_ui.button( { 160.0f, 1130.0f, 400.0f, 90.0f }, m_ui.text( "ui.continue" ), 40.0f ) )
        s.m_phase = PhaseE::FEEDBACK;
}

namespace
{

constexpr double GlideTime   = 0.25;   ///< seconds a played card glides to its place
constexpr double CollectTime = 0.35;   ///< seconds a taken trick glides to its winner
constexpr double Settled     = -1.0e9; ///< the moment of a card that lies still
constexpr float  MedalR      = 32.0f;  ///< the radius of an opponent's medallion (64 across, as in the design)
constexpr Color  Ivory       = { 247, 242, 229, 255 }; ///< the emblems and the medallions' rims
constexpr Color  Dimmed      = { 158, 158, 158, 255 }; ///< a card of the hand that may not be played (62 %)
constexpr int    DealPackets = 12;     ///< the packets dealt: three rounds of four
constexpr double DealGap     = 0.065;  ///< seconds between two packets
constexpr double DealFlight  = 0.28;   ///< seconds a packet flies
constexpr double FlipGap     = 0.03;   ///< seconds between two cards of the hand turning open
constexpr double FlipTime    = 0.3;    ///< seconds a card of the hand takes to fan out and turn
constexpr float  PacketW     = 46.0f;  ///< a flying packet's width

/** @brief A card's box of a width around a point.
 *  @param[in] centre the middle
 *  @param[in] width the width
 *  @return the box
 */
Rectangle cardAround( Vector2 centre, float width )
{
    return { centre.x - width * 0.5f, centre.y - width * CardRatio * 0.5f, width, width * CardRatio };
}

/** @brief The box between two boxes.
 *  @param[in] a the box at 0
 *  @param[in] b the box at 1
 *  @param[in] t how far, 0 to 1
 *  @return the box
 */
Rectangle between( Rectangle a, Rectangle b, float t )
{
    return { a.x + ( b.x - a.x ) * t, a.y + ( b.y - a.y ) * t, a.width + ( b.width - a.width ) * t,
             a.height + ( b.height - a.height ) * t };
}

/** @brief How far a motion has come, clamped to 0 to 1.
 *  @param[in] now the time
 *  @param[in] from its start
 *  @param[in] span its length
 *  @return the fraction
 */
float fraction( double now, double from, double span )
{
    return static_cast<float>( std::clamp( ( now - from ) / span, 0.0, 1.0 ) );
}

/** @brief Slows down towards the end (cubic).
 *  @param[in] t 0 to 1
 *  @return 0 to 1
 */
float easeOut( float t )
{
    const float u = 1.0f - t;
    return 1.0f - u * u * u;
}

/** @brief A point at an angle and a distance from another.
 *  @param[in] c the other point
 *  @param[in] degrees the angle, clockwise from the right (the screen's y points down)
 *  @param[in] distance the distance
 *  @return the point
 */
Vector2 polar( Vector2 c, float degrees, float distance )
{
    const float a = degrees * DEG2RAD;
    return { c.x + std::cos( a ) * distance, c.y + std::sin( a ) * distance };
}

/** @brief A filled triangle whatever the order of its corners.
 *  @param[in] a a corner
 *  @param[in] b a corner
 *  @param[in] c a corner
 *  @param[in] colour the colour
 */
void triangle( Vector2 a, Vector2 b, Vector2 c, Color colour )
{
    // raylib draws only counter-clockwise triangles; one of the two orders is.
    DrawTriangle( a, b, c, colour );
    DrawTriangle( a, c, b, colour );
}

/** @brief The colour of a character's medallion.
 *  @param[in] who the index into doko::character()
 *  @return the colour
 */
Color characterColour( int who )
{
    static const Color colours[ doko::CharacterCount ] = {
        { 168, 72, 92, 255 },  // greta: rose
        { 62, 92, 152, 255 },  // anton: slate blue
        { 36, 120, 128, 255 }, // ilse: teal
        { 136, 90, 52, 255 },  // bruno: brown
        { 116, 72, 138, 255 }, // frieda: plum
        { 148, 52, 50, 255 },  // konrad: deep red
        { 168, 128, 40, 255 }, // wilma: ochre
        { 78, 84, 100, 255 },  // henning: slate grey
    };
    return colours[ std::clamp( who, 0, doko::CharacterCount - 1 ) ];
}

/** @brief A character's emblem: flower, star, moon, mountains, sun, crown, waves, fir.
 *  @param[in] who the index into doko::character()
 *  @param[in] c the middle
 *  @param[in] s the emblem's half size
 */
void drawEmblem( int who, Vector2 c, float s )
{
    const Color ink = Ivory;
    switch ( std::clamp( who, 0, doko::CharacterCount - 1 ) )
    {
    case 0: // a flower
        for ( int k = 0; k < 5; ++k )
            DrawCircleV( polar( c, -90.0f + k * 72.0f, s * 0.55f ), s * 0.42f, ink );
        DrawCircleV( c, s * 0.32f, colours::Gold );
        break;
    case 1: // a star
        for ( int k = 0; k < 5; ++k )
        {
            const Vector2 tip    = polar( c, -90.0f + k * 72.0f, s );
            const Vector2 before = polar( c, -126.0f + k * 72.0f, s * 0.42f );
            const Vector2 after  = polar( c, -54.0f + k * 72.0f, s * 0.42f );
            triangle( c, before, tip, ink );
            triangle( c, tip, after, ink );
        }
        break;
    case 2: // a crescent moon
        DrawCircleV( c, s * 0.85f, ink );
        DrawCircleV( { c.x + s * 0.4f, c.y - s * 0.22f }, s * 0.72f, characterColour( who ) );
        break;
    case 3: // two mountains
        triangle( { c.x + s * 0.45f, c.y - s * 0.35f }, { c.x - s * 0.15f, c.y + s * 0.6f }, { c.x + s, c.y + s * 0.6f },
                  colours::Soft );
        triangle( { c.x - s * 0.25f, c.y - s * 0.8f }, { c.x - s, c.y + s * 0.6f }, { c.x + s * 0.5f, c.y + s * 0.6f },
                  ink );
        break;
    case 4: // a sun
        DrawCircleV( c, s * 0.46f, ink );
        for ( int k = 0; k < 8; ++k )
            DrawLineEx( polar( c, k * 45.0f, s * 0.64f ), polar( c, k * 45.0f, s * 1.0f ), s * 0.16f, ink );
        break;
    case 5: // a crown
    {
        DrawRectangleV( { c.x - s * 0.8f, c.y + s * 0.12f }, { s * 1.6f, s * 0.46f }, ink );
        const float tips[]   = { -0.8f, 0.0f, 0.8f };
        const float height[] = { -0.5f, -0.78f, -0.5f };
        for ( int k = 0; k < 3; ++k )
        {
            const float x = c.x + tips[ k ] * s;
            triangle( { x, c.y + height[ k ] * s }, { std::max( x - s * 0.38f, c.x - s * 0.8f ), c.y + s * 0.14f },
                      { std::min( x + s * 0.38f, c.x + s * 0.8f ), c.y + s * 0.14f }, ink );
            DrawCircleV( { x, c.y + height[ k ] * s }, s * 0.13f, colours::Gold );
        }
        break;
    }
    case 6: // three waves
        for ( int row = -1; row <= 1; ++row )
        {
            Vector2 last = { c.x - s * 0.85f, c.y + row * s * 0.48f };
            for ( int k = 1; k <= 16; ++k )
            {
                const float   x    = -0.85f + k * 1.7f / 16.0f;
                const Vector2 next = { c.x + x * s, c.y + row * s * 0.48f + std::sin( x * PI * 2.2f ) * s * 0.14f };
                DrawLineEx( last, next, s * 0.15f, ink );
                last = next;
            }
        }
        break;
    default: // a fir
        DrawRectangleV( { c.x - s * 0.12f, c.y + s * 0.55f }, { s * 0.24f, s * 0.35f }, ink );
        triangle( { c.x, c.y - s * 0.2f }, { c.x - s * 0.85f, c.y + s * 0.6f }, { c.x + s * 0.85f, c.y + s * 0.6f }, ink );
        triangle( { c.x, c.y - s * 0.62f }, { c.x - s * 0.65f, c.y + s * 0.15f }, { c.x + s * 0.65f, c.y + s * 0.15f },
                  ink );
        triangle( { c.x, c.y - s * 1.0f }, { c.x - s * 0.45f, c.y - s * 0.3f }, { c.x + s * 0.45f, c.y - s * 0.3f },
                  ink );
        break;
    }
}

/** @brief A medallion's ground: the glow, the shadow, the rim and the disc with a soft light on it.
 *  @param[in] c the middle
 *  @param[in] r the radius
 *  @param[in] fill the disc's colour
 *  @param[in] glow how strong a golden glow around it is, 0 for none
 */
void drawMedalGround( Vector2 c, float r, Color fill, float glow )
{
    if ( glow > 0.0f )
        for ( int i = 0; i < 6; ++i )
        {
            const float inner = r + 2.0f + i * 2.0f;
            DrawRing( c, inner, inner + 2.0f, 0.0f, 360.0f, 48, Fade( colours::Gold, glow * ( 0.6f - i * 0.1f ) ) );
        }
    // Shadow and rim in proportion: the small medallions of the Spickzettel are a third of the table's.
    const float rim = std::min( 2.0f, r / 8.0f );
    DrawCircleV( { c.x + r / 15.0f, c.y + r / 7.5f }, r + rim, Fade( BLACK, 0.25f ) );
    DrawCircleV( c, r + rim, glow > 0.0f ? colours::Gold : Ivory );
    DrawCircleV( c, r - rim * 0.5f, fill );
    DrawCircleV( { c.x - r * 0.2f, c.y - r * 0.25f }, r * 0.62f, ColorBrightness( fill, 0.08f ) );
}

/** @brief An opponent's medallion: a disc in the character's colour with its emblem, and a glow when it is to play.
 *  @param[in] c the middle
 *  @param[in] who the index into doko::character()
 *  @param[in] glow how strong the glow of the player to move is, 0 for none
 *  @param[in] r the radius
 */
void drawMedal( Vector2 c, int who, float glow, float r = MedalR )
{
    drawMedalGround( c, r, characterColour( who ), glow );
    drawEmblem( who, c, r * 0.58f );
}

/** @brief Draws a card turned about its middle, with a gold rim or a soft gold glow around it.
 *  @param[in] ui the drawing
 *  @param[in] card the card
 *  @param[in] box where it lies before it is turned
 *  @param[in] degrees how far it is turned, clockwise
 *  @param[in] tint the card's tint (WHITE: as it is)
 *  @param[in] rim the gold rim's thickness, 0 for none
 *  @param[in] glow how strong the glow of a trick's winning card is, 0 for none
 */
void drawTurned( const Ui &ui, doko::Card card, Rectangle box, float degrees, Color tint, float rim, float glow )
{
    ui.turn( { box.x + box.width * 0.5f, box.y + box.height * 0.5f }, degrees );
    const Rectangle local = { -box.width * 0.5f, -box.height * 0.5f, box.width, box.height };
    for ( int ring = 0; glow > 0.0f && ring < 3; ++ring )
    {
        const float out = 3.0f + ring * 3.0f;
        DrawRectangleRoundedLinesEx( { local.x - out, local.y - out, local.width + 2 * out, local.height + 2 * out },
                                     0.1f, 8, 3.0f, Fade( colours::Gold, glow * ( 0.6f - ring * 0.18f ) ) );
    }
    ui.drawCard( card, local, tint );
    if ( rim > 0.0f )
        DrawRectangleRoundedLinesEx( { local.x - rim, local.y - rim, local.width + 2.0f * rim,
                                       local.height + 2.0f * rim },
                                     0.09f, 8, rim, colours::Gold );
    ui.unturn();
}

/** @brief Draws a card's back turned about its middle.
 *  @param[in] ui the drawing
 *  @param[in] box where it lies before it is turned
 *  @param[in] degrees how far it is turned, clockwise
 */
void drawBackTurned( const Ui &ui, Rectangle box, float degrees )
{
    ui.turn( { box.x + box.width * 0.5f, box.y + box.height * 0.5f }, degrees );
    ui.drawBack( { -box.width * 0.5f, -box.height * 0.5f, box.width, box.height } );
    ui.unturn();
}

/** @brief A speech bubble of paper with a gold rim, its tail pointing at a point below it or beside it.
 *  @param[in] ui the drawing
 *  @param[in] box the bubble
 *  @param[in] tip where the tail points (below the box, or left or right of it)
 *  @param[in] text the word
 *  @param[in] size the text's height
 *  @param[in] alpha how visible it is, 0 to 1
 *  @param[in] pop how far it has popped up (0.55 to 1; the tail's width)
 */
void drawBubble( const Ui &ui, Rectangle box, Vector2 tip, const std::string &text, float size, float alpha, float pop )
{
    const Color     paper = Fade( colours::Paper, alpha );
    const Color     gold  = Fade( colours::Gold, alpha );
    const Rectangle shade = { box.x + 2.0f, box.y + 5.0f, box.width, box.height };
    const Rectangle rim   = { box.x - 2.0f, box.y - 2.0f, box.width + 4.0f, box.height + 4.0f };
    const float     t     = 10.0f * pop, inner = 7.0f * pop;
    DrawRectangleRounded( shade, 0.6f, 10, Fade( BLACK, 0.3f * alpha ) );
    DrawRectangleRounded( rim, 0.6f, 10, gold );
    // The tail from the edge facing the point: the bottom, or the left or right side.
    Vector2 a, b, a2, b2;
    if ( tip.y > box.y + box.height )
    {
        const float x = std::clamp( tip.x, box.x + 18.0f, box.x + box.width - 18.0f );
        const float y = box.y + box.height;
        a = { x - t, y }, b = { x + t, y }, a2 = { x - inner, y - 1.0f }, b2 = { x + inner, y - 1.0f };
    }
    else
    {
        const float x  = tip.x < box.x ? box.x : box.x + box.width;
        const float in = tip.x < box.x ? 1.0f : -1.0f;
        const float y  = std::clamp( tip.y, box.y + 12.0f, box.y + box.height - 12.0f );
        a = { x, y - t }, b = { x, y + t }, a2 = { x + in, y - inner }, b2 = { x + in, y + inner };
    }
    triangle( a, b, { tip.x, tip.y }, gold );
    DrawRectangleRounded( box, 0.6f, 10, paper );
    const Vector2 back = { tip.x + ( a.x == b.x ? ( tip.x < box.x ? 3.0f : -3.0f ) : 0.0f ),
                           tip.y - ( a.x == b.x ? 0.0f : 3.0f ) };
    triangle( a2, b2, back, paper );
    ui.draw( text, box.x + box.width * 0.5f, box.y + ( box.height - size ) * 0.5f - 1.0f, size,
             Fade( colours::Ink, alpha ), AlignE::CENTRE, FontE::SEMIBOLD );
}

/** @brief The special points of the trick just finished that the player may see (TSR 7.2.3): a Doppelkopf always,
 *         a Fuchs caught only when the parties of its owner and of the winner are known to the player (else it would
 *         tell them), a Karlchen in the last trick. None in a solo or without special points.
 *  @param[in] g the game, its last trick finished
 *  @param[out] ours the player's own party, known as such, has won one of them
 *  @return the slots in the trick (-1 for the whole trick) and the text keys of their labels
 */
std::vector<std::pair<int, std::string>> specialsOf( const doko::Game &g, bool &ours )
{
    std::vector<std::pair<int, std::string>> labels;
    ours                       = false;
    const doko::ContractE kind = g.contract();
    if ( kind == doko::ContractE::SOLO || kind == doko::ContractE::SILENT_WEDDING || !g.rules().m_specialPoints ||
         g.tricks().empty() )
        return labels;
    const doko::TrickT   &t = g.tricks().back();
    const doko::PartyView view( g, 0 );
    auto                  known = [&]( int seat ) { return seat == 0 || view.partyOf( seat ).has_value(); };
    const doko::PartyE    side  = g.partyOf( t.m_winner );
    if ( t.points() >= 40 )
        labels.push_back( { -1, "free.mark.doppelkopf" } );
    const doko::Card fox = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
    for ( int pos = 0; pos < doko::PlayerCount; ++pos )
    {
        const int owner = t.playerAt( pos );
        if ( t.m_cards[ pos ] == fox && g.partyOf( owner ) != side && known( owner ) && known( t.m_winner ) )
            labels.push_back( { pos, "free.mark.fox" } );
    }
    const doko::Card karlchen = { doko::SuitE::CLUBS, doko::RankE::JACK };
    const int        position = ( t.m_winner - t.m_leader + doko::PlayerCount ) % doko::PlayerCount;
    if ( g.isOver() && t.m_cards[ position ] == karlchen )
        labels.push_back( { position, "free.mark.karlchen" } );
    ours = !labels.empty() && side == g.partyOf( 0 ) && known( t.m_winner );
    return labels;
}

/** @brief A small golden label over the table, popping in.
 *  @param[in] ui the drawing
 *  @param[in] text the label
 *  @param[in] centre its middle
 *  @param[in] grow how far it has popped in, 0 to 1
 */
void drawLabel( const Ui &ui, const std::string &text, Vector2 centre, float grow )
{
    if ( grow <= 0.0f )
        return;
    const float     pop  = grow < 0.7f ? grow / 0.7f * 1.12f : 1.12f - ( grow - 0.7f ) / 0.3f * 0.12f;
    const float     size = 24.0f * pop;
    const float     w    = ui.width( text, size ) + 24.0f * pop;
    const float     h    = size + 12.0f * pop;
    const Rectangle box  = { centre.x - w * 0.5f, centre.y - h * 0.5f, w, h };
    DrawRectangleRounded( { box.x + 2.0f, box.y + 3.0f, box.width, box.height }, 1.0f, 12, Fade( BLACK, 0.3f ) );
    DrawRectangleRounded( box, 1.0f, 12, colours::FeltDark );
    DrawRectangleRoundedLinesEx( box, 1.0f, 12, 2.0f, colours::Gold );
    ui.draw( text, centre.x, centre.y - size * 0.55f, size, colours::Gold, AlignE::CENTRE );
}

} // namespace

void drawCharacterMedal( Vector2 c, int who, float r )
{
    drawMedal( c, who, 0.0f, r );
}

void App::freeMedal( Vector2 c, int seat, float radius, float glow ) const
{
    if ( seat > 0 )
    {
        drawMedal( c, m_free.m_round.characterAt( seat ), glow, radius );
        return;
    }
    // The player has no character: a dark disc that says "Du".
    drawMedalGround( c, radius, colours::FeltDark, glow );
    const float size = radius * 0.85f;
    m_ui.draw( seatName( 0 ), c.x, c.y - size * 0.52f, size, colours::Gold, AlignE::CENTRE );
}

bool App::freeDeal( const FanT &fan, const RectT *seats )
{
    FreeT             &f    = m_free;
    const doko::Round &r    = f.m_round;
    const auto        &hand = r.m_hands[ 0 ];
    const int          n    = static_cast<int>( hand.size() );
    if ( f.m_dealAt < 0.0 )
        return false;
    const double t        = m_now - f.m_dealAt;
    const double flipFrom = ( DealPackets - 1 ) * DealGap + DealFlight;
    if ( n == 0 || static_cast<int>( fan.m_cards.size() ) != n || t >= flipFrom + ( n - 1 ) * FlipGap + FlipTime ||
         m_ui.released() )
    {
        f.m_dealAt = -1.0;
        return false;
    }
    // The pile in the middle of the fan.
    const RectT     middle = fan.m_cards[ n / 2 ];
    const Rectangle stack  = { middle.m_x + ( n % 2 == 0 ? -fan.m_step * 0.5f : 0.0f ), middle.m_y, fan.m_w, fan.m_h };
    // The dealer deals from the seat; the player from just under the own cards.
    const Vector2 from = r.m_dealer == 0 ? Vector2{ stack.x + stack.width * 0.5f, stack.y + stack.height + 30.0f }
                                         : middleOf( seats[ r.m_dealer ] );
    int home = 0; // packets that have reached the player
    for ( int i = 0; i < DealPackets; ++i )
    {
        const int   seat = ( r.m_dealer + 1 + i ) % doko::PlayerCount;
        const float p    = static_cast<float>( ( t - i * DealGap ) / DealFlight );
        if ( p < 0.0f )
            break;
        if ( p >= 1.0f && seat == 0 )
        {
            ++home;
            continue;
        }
        const Rectangle start   = cardAround( from, PacketW );
        const Rectangle seatBox = cardAround( middleOf( seats[ seat ] ), PacketW * 0.8f );
        if ( seat == 0 )
            m_ui.drawBack( between( start, stack, easeOut( p ) ) );
        else if ( p < 1.0f )
            m_ui.drawBack( between( start, seatBox, easeOut( p ) ) );
        else if ( p < 1.4f )
            m_ui.drawBack( cardAround( middleOf( seats[ seat ] ), seatBox.width * ( 1.4f - p ) / 0.4f ) ); // into it
    }
    if ( t < flipFrom )
    {
        // The player's packets on a small pile.
        for ( int k = 0; k < home; ++k )
            m_ui.drawBack( { stack.x - k * 2.0f, stack.y - k * 2.0f, stack.width, stack.height } );
        return true;
    }
    // The hand fans out from the pile and turns open card by card, in the order it will lie in.
    const doko::Game          normal( r.m_rules, r.m_hands, 0 );
    const std::vector<size_t> order = handOrder( hand, &normal );
    for ( int k = 0; k < n; ++k )
    {
        const float     q    = fraction( m_now, f.m_dealAt + flipFrom + k * FlipGap, FlipTime );
        const float     e    = easeOut( std::min( 1.0f, q * 1.5f ) );
        const Rectangle box  = between( stack, rectOf( fan.m_cards[ k ] ), e );
        const float     s    = std::abs( 1.0f - 2.0f * q ); // the card's width while it turns
        if ( s < 0.02f )
            continue;
        const Rectangle thin = { box.x + box.width * ( 1.0f - s ) * 0.5f, box.y, box.width * s, box.height };
        if ( q < 0.5f )
            drawBackTurned( m_ui, thin, fan.m_angles[ k ] * e );
        else
            drawTurned( m_ui, hand[ order[ k ] ], thin, fan.m_angles[ k ] * e, WHITE, 0.0f, 0.0f );
    }
    return true;
}

int App::freeHand( const std::vector<doko::Card> &cards, const FanT &fan, const std::vector<doko::Card> &legal,
                   const std::vector<bool> &raised, const doko::Game &game, std::vector<Rectangle> *boxes )
{
    const size_t n = cards.size();
    if ( boxes )
        boxes->assign( n, Rectangle{} );
    if ( n == 0 || fan.m_cards.size() != n )
        return -1;
    // The order on screen; the indices stay those of cards.
    const std::vector<size_t> order = handOrder( cards, &game );
    const float               raise = std::min( 24.0f, fan.m_w * 0.17f ); // TableLayoutT::m_raise
    const bool                mouse = m_ui.input() == InputE::MOUSE;
    int                       hit   = -1;
    int                       top   = -1; // the card under the mouse or the cursor: drawn last, on top
    std::vector<Rectangle>    shown( n );
    std::vector<bool>         ok( n ), rim( n );
    // First the boxes to tap (in the order of the cards, for the gamepad), then the drawing.
    for ( size_t at = 0; at < n; ++at )
    {
        const size_t i  = order[ at ];
        ok[ at ]        = std::find( legal.begin(), legal.end(), cards[ i ] ) != legal.end();
        Rectangle box   = rectOf( fan.m_cards[ at ] );
        // The visible strip of an overlapped card is what a tap hits; the gamepad goes along the cards to play.
        Rectangle strip = box;
        if ( at + 1 < n )
            strip.width = fan.m_step;
        const TargetE kind = ok[ at ] ? TargetE::CARD : TargetE::NONE;
        if ( m_ui.tapped( strip, kind ) )
            hit = static_cast<int>( i );
        const bool cursor = kind == TargetE::CARD && m_ui.focused();
        const bool hover  = ok[ at ] && mouse && CheckCollisionPointRec( m_ui.pointer(), strip );
        const bool lift   = ( i < raised.size() && raised[ i ] ) || cursor || hover;
        if ( lift )
            box.y -= raise;
        rim[ at ]   = cursor || hover;
        top         = rim[ at ] ? static_cast<int>( at ) : top;
        shown[ at ] = box;
        if ( boxes )
            ( *boxes )[ i ] = box;
    }
    auto drawOne = [&]( size_t at )
    {
        const Color tint = legal.empty() || ok[ at ] ? WHITE : Dimmed;
        drawTurned( m_ui, cards[ order[ at ] ], shown[ at ], fan.m_angles[ at ], tint, rim[ at ] ? 3.0f : 0.0f,
                    0.0f );
    };
    for ( size_t at = 0; at < n; ++at )
        if ( static_cast<int>( at ) != top )
            drawOne( at );
    if ( top >= 0 )
        drawOne( static_cast<size_t>( top ) );
    return hit;
}

void App::freeMotion()
{
    FreeT              &f     = m_free;
    MotionT            &mo    = f.m_motion;
    const doko::Game   &g     = *f.m_round.m_game;
    const TableLayoutT  l     = tableLayout( m_ui.fit() );
    const int           count = g.trickIndex() * doko::PlayerCount + g.current().m_played;
    // The sounds waiting for their moment: the swish when the trick starts to glide, the chime once it lies whole.
    if ( mo.m_swishAt > 0.0 && m_now >= mo.m_swishAt )
    {
        mo.m_swishAt = 0.0;
        m_ui.soundCollect();
    }
    if ( mo.m_chimeAt > 0.0 && m_now >= mo.m_chimeAt )
    {
        mo.m_chimeAt = 0.0;
        m_ui.soundChime();
    }
    if ( count == mo.m_count )
        return;
    if ( mo.m_count < 0 || count != mo.m_count + 1 )
    {
        // A card taken back, a game loaded or begun: everything lies still.
        mo.m_count = count;
        mo.m_at.fill( Settled );
        mo.m_collectFrom = mo.m_collectTo = 0.0;
        mo.m_swishAt = mo.m_chimeAt = 0.0;
        mo.m_labels.clear();
        return;
    }
    mo.m_count                = count;
    const bool          done  = g.current().m_played == 0;
    const doko::TrickT &trick = done ? g.tricks().back() : g.current();
    const int           slot  = done ? doko::PlayerCount - 1 : trick.m_played - 1;
    const int           seat  = trick.playerAt( slot );
    const float         cardW = l.m_trickCard[ 0 ].m_w;
    mo.m_at[ slot ]           = m_now;
    if ( seat == 0 )
    {
        // From the hand, where the card lay when it was drawn last.
        Rectangle from = cardAround( middleOf( l.m_hand ), cardW );
        for ( size_t i = 0; i < mo.m_handCards.size() && i < mo.m_handBoxes.size(); ++i )
            if ( mo.m_handCards[ i ] == trick.m_cards[ slot ] )
                from = mo.m_handBoxes[ i ];
        mo.m_from[ slot ] = from;
    }
    else
        mo.m_from[ slot ] = cardAround( middleOf( l.m_seat[ seat ] ), cardW * 0.2f );
    if ( done )
    {
        // The trick shown whole, then gliding to its winner at the end of the time it is shown; without that time
        // (autoplay) right after the last card has come.
        const double hold = f.m_lastUntil - m_now;
        mo.m_collectTo    = hold > GlideTime + CollectTime + 0.3 ? f.m_lastUntil : m_now + GlideTime + 0.1 + CollectTime;
        mo.m_collectFrom  = mo.m_collectTo - CollectTime;
        mo.m_swishAt      = mo.m_collectFrom;
        bool ours         = false;
        mo.m_labels       = specialsOf( g, ours );
        mo.m_chimeAt      = ours ? m_now + GlideTime : 0.0;
    }
}

void App::freeTrick( bool showingLast, int layer )
{
    FreeT             &f  = m_free;
    const MotionT     &mo = f.m_motion;
    const doko::Game  &g  = *f.m_round.m_game;
    const TableLayoutT l  = tableLayout( m_ui.fit() );
    // Where a card of the trick on the table is now: gliding from where it came from (and turning), or still.
    auto place = [&]( int slot, int seat, float &angle )
    {
        const Rectangle rest = rectOf( l.m_trickCard[ seat ] );
        angle                = l.m_trickAngle[ seat ];
        if ( mo.m_at[ slot ] <= Settled )
            return rest;
        const float t = easeOut( fraction( m_now, mo.m_at[ slot ], GlideTime ) );
        angle *= t;
        return between( mo.m_from[ slot ], rest, t );
    };
    const bool glides = mo.m_collectTo > 0.0;
    if ( f.m_last && ( glides ? m_now < mo.m_collectTo : showingLast ) )
    {
        const doko::TrickT &trick      = *f.m_last;
        const bool          collecting = glides && m_now >= mo.m_collectFrom;
        // Gliding to the winner it lies under the hand (the player's tricks go there) and the medallions.
        if ( ( layer == 0 ) == collecting )
        {
            const float     t   = fraction( m_now, mo.m_collectFrom, CollectTime );
            const float     e   = t * t * ( 3.0f - 2.0f * t );
            const float     w   = l.m_trickCard[ 0 ].m_w;
            const Rectangle to  = trick.m_winner != 0
                                      ? cardAround( middleOf( l.m_seat[ trick.m_winner ] ), w * 0.2f )
                                      : cardAround( { l.m_hand.m_x + l.m_hand.m_w * 0.5f,
                                                      l.m_hand.m_y + l.m_hand.m_h * 0.6f },
                                                    w * 0.5f );
            for ( int i = 0; i < doko::PlayerCount; ++i )
            {
                const int seat  = trick.playerAt( i );
                float     angle = 0.0f;
                Rectangle box   = place( i, seat, angle );
                if ( collecting )
                {
                    box = between( rectOf( l.m_trickCard[ seat ] ), to, e );
                    angle *= 1.0f - e;
                }
                // The winning card glows softly once the trick lies whole; the leading card has its gold rim.
                float glow = 0.0f;
                if ( !collecting && seat == trick.m_winner )
                    glow = mo.m_at[ 3 ] <= Settled ? 1.0f : fraction( m_now, mo.m_at[ 3 ] + GlideTime, 0.25 );
                drawTurned( m_ui, trick.m_cards[ i ], box, angle, WHITE, i == 0 && !collecting ? 3.0f : 0.0f, glow );
            }
            // The special points it brings, once it lies whole: on the lower edge of their card (the index stays
            // free), a Doppelkopf in the middle of the table.
            if ( !collecting )
            {
                const double whole = mo.m_at[ 3 ] <= Settled ? Settled : mo.m_at[ 3 ] + GlideTime;
                const float  grow  = whole <= Settled ? 1.0f : fraction( m_now, whole, 0.2 );
                const RectT  low = l.m_trickCard[ 0 ], high = l.m_trickCard[ 2 ];
                for ( const auto &[ slot, key ] : mo.m_labels )
                {
                    Vector2 at = { l.m_hand.m_x + l.m_hand.m_w * 0.5f, ( high.m_y + low.m_y + low.m_h ) * 0.5f };
                    if ( slot >= 0 )
                    {
                        const RectT box = l.m_trickCard[ trick.playerAt( slot ) ];
                        at              = { box.m_x + box.m_w * 0.5f, box.m_y + box.m_h - 10.0f };
                    }
                    drawLabel( m_ui, m_ui.text( key ), at, grow );
                }
            }
        }
    }
    if ( layer == 1 && !showingLast )
        for ( int i = 0; i < g.current().m_played; ++i )
        {
            float           angle = 0.0f;
            const Rectangle box   = place( i, g.current().playerAt( i ), angle );
            drawTurned( m_ui, g.current().m_cards[ i ], box, angle, WHITE, i == 0 ? 3.0f : 0.0f, 0.0f );
        }
}

void App::freeBubbles()
{
    std::vector<BubbleT> &bubbles = m_free.m_say.m_bubbles;
    const TableLayoutT    l       = tableLayout( m_ui.fit() );
    const float           cw      = m_ui.canvasWidth();
    std::erase_if( bubbles, [&]( const BubbleT &b ) { return m_now >= b.m_at + BubbleTime; } );
    for ( BubbleT &b : bubbles )
    {
        if ( m_now < b.m_at )
            continue;
        if ( !b.m_heard )
        {
            b.m_heard = true;
            // A character's own voice for the opponents (the synthetic notes when the voices are off); the player's
            // own bubble keeps the notes.
            if ( b.m_seat > 0 && !b.m_line.empty() && m_ui.audio().voices() )
                m_ui.audio().voice( doko::character( m_free.m_round.characterAt( b.m_seat ) ).m_id, b.m_line );
            else
                m_ui.soundSay();
            if ( m_options.m_autoplay && m_options.m_screen == "freeaids" )
            {
                std::printf( "say: %.2f s, seat %d, %s\n", m_now, b.m_seat, b.m_text.c_str() );
                std::fflush( stdout );
            }
        }
        // It pops up from its tail's tip, stays, and fades at the end.
        const float pop   = 0.55f + 0.45f * easeOut( fraction( m_now, b.m_at, 0.16 ) );
        const float alpha = 1.0f - fraction( m_now, b.m_at + BubbleTime - 0.4, 0.4 );
        const float text  = l.m_wide ? 22.0f : 26.0f;
        const float size  = text * pop;
        const float w     = std::max( 70.0f, m_ui.width( b.m_text, text, FontE::SEMIBOLD ) + 32.0f ) * pop;
        const float h     = 42.0f * pop;
        const float tail  = 10.0f * pop;
        // The tail points at the seat's medallion: from above at the sides (in landscape from its inner top
        // corner), from the left at the opposite seat, from above the hand at the player. The box stays on the
        // canvas.
        const Vector2 c = middleOf( l.m_seat[ b.m_seat ] );
        const float   r = l.m_medalR;
        Vector2       tip;
        Rectangle     box;
        if ( b.m_seat == 0 )
        {
            tip = { l.m_hand.m_x + 72.0f, l.m_turn.m_y + l.m_turn.m_h + 4.0f };
            box = { l.m_hand.m_x + 24.0f, tip.y - tail - h, w, h };
        }
        else if ( b.m_seat == 2 )
        {
            tip = { c.x - r - 4.0f, c.y };
            box = { tip.x - tail - w, c.y - h * 0.5f, w, h };
        }
        else if ( l.m_wide )
        {
            const float in = b.m_seat == 1 ? 1.0f : -1.0f;
            tip            = { c.x + in * r * 0.7f, c.y - r * 0.7f - 2.0f };
            box            = { b.m_seat == 1 ? tip.x - 14.0f : tip.x + 14.0f - w, tip.y - tail - h, w, h };
        }
        else
        {
            tip = { c.x, c.y - r - 6.0f };
            box = { b.m_seat == 1 ? 8.0f : cw - 8.0f - w, tip.y - tail - h, w, h };
        }
        box.x = std::clamp( box.x, 8.0f, cw - 8.0f - box.width );
        drawBubble( m_ui, box, tip, b.m_text, size, alpha, pop );
    }
}

void App::freeSeats()
{
    const doko::Round    &r = m_free.m_round;
    const doko::Game     &g = *r.m_game;
    const doko::PartyView view( g, 0 );
    const TableLayoutT    l = tableLayout( m_ui.fit() );
    // The glow of the player to move breathes slowly.
    const float glow = 0.75f + 0.25f * std::sin( static_cast<float>( m_now ) * 2.6f );
    for ( int seat = 1; seat < doko::PlayerCount; ++seat )
    {
        const Vector2 c    = middleOf( l.m_seat[ seat ] );
        const float   rad  = l.m_medalR;
        const bool    move = seat == g.toPlay() && !g.isOver();
        const int     held = static_cast<int>( g.hand( seat ).size() );
        drawMedal( c, r.characterAt( seat ), move ? glow : 0.0f, rad );
        // The name, the party when the player knows it, the cards still held.
        const std::string name  = seatName( seat );
        const Color       ink   = move ? theme::TitleGold : theme::Cream;
        const std::string cards = m_ui.text( held == 1 ? "free.card_left" : "free.cards_left",
                                             { std::to_string( held ) } );
        const std::optional<doko::PartyE> p = view.partyOf( seat );
        const std::string party = p ? m_ui.text( "party." + std::to_string( static_cast<int>( *p ) ) ) : "";
        const Color partyInk    = p && *p == doko::PartyE::RE ? theme::GoldText : theme::Kontra;
        const float nameSize = l.m_wide ? 20.0f : 24.0f, lineSize = l.m_wide ? 16.0f : 20.0f;
        if ( l.m_nameBeside && seat == 2 )
        {
            const float x = c.x + rad + 14.0f;
            m_ui.draw( name, x, c.y - 30.0f, nameSize, ink, AlignE::LEFT, FontE::SEMIBOLD );
            float at = x;
            if ( !party.empty() )
            {
                m_ui.draw( party + " · ", at, c.y + 3.0f, lineSize, partyInk, AlignE::LEFT, FontE::MEDIUM );
                at += m_ui.width( party + " · ", lineSize, FontE::MEDIUM );
            }
            m_ui.draw( cards, at, c.y + 3.0f, lineSize, theme::Soft );
        }
        else if ( seat == 2 )
        {
            // One line under the medallion: the trick lies just below.
            const std::string rest = " · " + ( party.empty() ? "" : party + " · " ) + cards;
            const float total = m_ui.width( name, nameSize, FontE::SEMIBOLD ) + m_ui.width( rest, lineSize + 2.0f );
            const float x     = c.x - total * 0.5f;
            const float y     = c.y + rad + 4.0f;
            m_ui.draw( name, x, y, nameSize, ink, AlignE::LEFT, FontE::SEMIBOLD );
            m_ui.draw( rest, x + m_ui.width( name, nameSize, FontE::SEMIBOLD ), y + 2.0f, lineSize + 2.0f,
                       theme::Soft );
        }
        else
        {
            const float y = c.y + rad + 6.0f;
            m_ui.draw( name, c.x, y, nameSize, ink, AlignE::CENTRE, FontE::SEMIBOLD );
            if ( l.m_wide )
            {
                // Party and cards on one line, the party in its colour.
                const std::string lead = party.empty() ? "" : party + " · ";
                const float       wl   = m_ui.width( lead, lineSize, FontE::MEDIUM );
                const float       x    = c.x - ( wl + m_ui.width( cards, lineSize ) ) * 0.5f;
                m_ui.draw( lead, x, y + 26.0f, lineSize, partyInk, AlignE::LEFT, FontE::MEDIUM );
                m_ui.draw( cards, x + wl, y + 26.0f, lineSize, theme::Soft );
            }
            else
            {
                if ( !party.empty() )
                    m_ui.draw( party, c.x, y + 30.0f, lineSize, partyInk, AlignE::CENTRE, FontE::MEDIUM );
                m_ui.draw( cards, c.x, y + ( party.empty() ? 30.0f : 54.0f ), lineSize, theme::Soft, AlignE::CENTRE );
            }
        }
    }
}

} // namespace app
