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

namespace app
{

namespace
{

constexpr float TableTop    = 110.0f;  ///< the top of the table area
constexpr float TableBottom = 700.0f;  ///< its bottom
constexpr float TrickW      = 120.0f;  ///< a card of a trick
constexpr float HandY       = 720.0f;  ///< the hand while playing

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
                   const std::vector<bool> &raised, const doko::Game *game )
{
    if ( cards.empty() )
        return -1;
    // The order on screen; the indices stay those of cards.
    std::vector<size_t> order( cards.size() );
    for ( size_t i = 0; i < order.size(); ++i )
        order[ i ] = i;
    if ( game )
    {
        const doko::GameTypeE type = game->type();
        const doko::Card      fox  = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
        const bool swines = game->swinesSeat() == 0 && doko::isTrump( fox, type );
        auto rank = [&]( doko::Card c )
        {
            const int group = doko::followGroup( c, type );
            const int top   = swines && c == fox ? 1000 : doko::strength( c, type );
            return ( group == doko::TrumpGroup ? 0 : 1 + group ) * 10000 - top;
        };
        std::stable_sort( order.begin(), order.end(),
                          [&]( size_t a, size_t b ) { return rank( cards[ a ] ) < rank( cards[ b ] ); } );
    }
    const float span = CanvasW - 40.0f - width;
    const float step = cards.size() > 1 ? std::min( width + 6.0f, span / ( cards.size() - 1 ) ) : 0.0f;
    const float left = ( CanvasW - ( step * ( cards.size() - 1 ) + width ) ) * 0.5f;
    int         hit  = -1;
    for ( size_t at = 0; at < cards.size(); ++at )
    {
        const size_t i    = order[ at ];
        const bool   lift = i < raised.size() && raised[ i ];
        const bool   ok   = std::find( legal.begin(), legal.end(), cards[ i ] ) != legal.end();
        Rectangle    box  = { left + at * step, y - ( lift ? 26.0f : 0.0f ), width, width * CardRatio };
        m_ui.drawCard( cards[ i ], box, legal.empty() || ok ? WHITE : Color{ 150, 150, 150, 255 } );
        // The visible strip of an overlapped card is what a tap hits.
        Rectangle hitBox = box;
        if ( at + 1 < cards.size() )
            hitBox.width = step;
        if ( m_ui.tapped( hitBox ) )
            hit = static_cast<int>( i );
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
        m_ui.draw( m_ui.text( "ui.pile", { std::to_string( s.m_pile ) } ), CanvasW - 20.0f, TableBottom - 30.0f, 22.0f,
                   colours::Soft, AlignE::RIGHT );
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
    const bool      autoNow = m_options.m_autoplay && m_now > m_autoAt;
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
            m_autoAt = m_now + 0.03;
            const trainer::QuestionT &q = t.m_questions[ s.m_question ];
            answer( GetRandomValue( 0, 9 ) < 9 ? q.m_answer : q.m_answer + 1 );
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
        const bool quick = s.m_lastRight && m_now - s.m_shownAt > ( m_options.m_autoplay ? 0.03 : 0.7 );
        if ( quick || m_ui.button( { 160.0f, 1130.0f, 400.0f, 90.0f }, m_ui.text( "ui.continue" ), 40.0f ) || autoNow )
        {
            m_autoAt = m_now + 0.03;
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
    const int hit = drawHand( g.hand( 0 ), HandY, 100.0f, legal, raised, &g );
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
        m_autoAt = m_now + 0.02;
    }
    else if ( m_now >= s.m_botAt || m_options.m_autoplay )
    {
        doko::Rng rng( t.m_dealSeed + static_cast<std::uint64_t>( g.trickIndex() * 4 + g.current().m_played ) );
        doko::botCalls( g, doko::BotStyleT(), rng );
        g.play( doko::botCard( g, doko::BotStyleT(), rng ) );
        m_ui.soundCard();
    }
    else
        return;
    s.m_botAt = m_now + 0.5;
    if ( g.current().m_played == 0 )
    {
        s.m_lastTrick = g.tricks().back();
        s.m_lastUntil = m_now + ( m_options.m_autoplay ? 0.0 : 1.1 );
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

} // namespace app
