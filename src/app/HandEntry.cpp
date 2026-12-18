/** @file HandEntry.cpp
 *  @brief The screen „Blatt eingeben“: the player taps together a hand from the real table (every card of the deck,
 *         each up to twice, sorted like the hand in a game), says who leads, and gets what the hand is worth against
 *         the bots of this app: its pattern, nothing / Re or Kontra / keine 90 (or Hochzeit and stille Hochzeit with
 *         both Kreuz-Damen) and the best solo, each with a short verdict (trainer::adviseHand).
 *
 *  The counting runs on a thread of its own, so that the screen keeps drawing. In landscape the cards stand at the left
 *  and the lead, the actions and the verdict at the right (handEntryLayout()); in portrait one below the other.
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include "trainer_core/HandAdvice.h"

#include <algorithm>
#include <cmath>
#include <future>
#include <thread>

namespace app
{

/** The state of the screen: the cards to choose from, the hand tapped in, and the judging. */
struct HandEntryT
{
    bool                                m_nines = false; ///< the deck the grid was built for
    std::vector<doko::Card>             m_kinds;         ///< every card of the deck once, in the order of a hand
    std::vector<int>                    m_count;         ///< per card how often it is in the hand, 0 to 2
    int                                 m_leader = 0;    ///< who leads to the first trick
    std::future<trainer::HandAdviceT>   m_job;           ///< the judging while it runs
    std::optional<trainer::HandAdviceT> m_result;        ///< the judging when done
    std::uint64_t                       m_seed = 1;      ///< the next judging's random numbers
    float                               m_scroll = 0.0f; ///< how far the verdict is scrolled in its panel
    float                               m_height = 0.0f; ///< the verdict's height (last frame)
};

namespace
{

constexpr int Deals = 300; ///< deals per option

/** @brief Every card of the deck once, as a hand is sorted in a game: the trumps from the highest, then Kreuz, Pik and
 *         Herz from the ace down.
 *  @param[in] rules the settings
 *  @return the cards
 */
std::vector<doko::Card> handOrder( const doko::RulesT &rules )
{
    std::vector<doko::Card> out = doko::trumpOrder( doko::GameTypeE::NORMAL, rules );
    std::vector<doko::Card> plain;
    for ( const doko::Card &c : doko::makeDeck( rules.m_nines ) )
        if ( !doko::isTrump( c, doko::GameTypeE::NORMAL ) && std::find( plain.begin(), plain.end(), c ) == plain.end() )
            plain.push_back( c );
    std::stable_sort( plain.begin(), plain.end(),
                      []( doko::Card a, doko::Card b )
                      {
                          if ( a.m_suit != b.m_suit )
                              return a.m_suit < b.m_suit;
                          return doko::strength( a, doko::GameTypeE::NORMAL ) >
                                 doko::strength( b, doko::GameTypeE::NORMAL );
                      } );
    out.insert( out.end(), plain.begin(), plain.end() );
    return out;
}

/** @brief A number of game points with one decimal and its sign.
 *  @param[in] value the number
 *  @return the text, "+1,5" or "-0,3"
 */
std::string points( double value )
{
    const long  tenths = std::lround( value * 10.0 );
    std::string s      = std::to_string( std::labs( tenths ) / 10 ) + "," + std::to_string( std::labs( tenths ) % 10 );
    return tenths > 0 ? "+" + s : tenths < 0 ? "-" + s : s;
}

/** @brief The text key of a solo's name.
 *  @param[in] kind the solo
 *  @return the key
 */
std::string soloName( doko::GameTypeE kind )
{
    switch ( kind )
    {
    case doko::GameTypeE::SOLO_QUEENS: return "solo.queens";
    case doko::GameTypeE::SOLO_JACKS: return "solo.jacks";
    case doko::GameTypeE::SOLO_CLUBS: return "solo.clubs";
    case doko::GameTypeE::SOLO_SPADES: return "solo.spades";
    case doko::GameTypeE::SOLO_HEARTS: return "solo.hearts";
    case doko::GameTypeE::SOLO_DIAMONDS: return "solo.diamonds";
    default: return "solo.aces";
    }
}

} // namespace

void App::handEntry()
{
    const doko::RulesT &rules = m_progress.m_rules;
    const bool          hold  = m_options.m_autoplay && m_options.m_screen == "handbusy";
    if ( !m_handEntry || m_handEntry->m_nines != rules.m_nines )
    {
        m_handEntry          = std::make_shared<HandEntryT>();
        m_handEntry->m_nines = rules.m_nines;
        m_handEntry->m_kinds = handOrder( rules );
        m_handEntry->m_count.assign( m_handEntry->m_kinds.size(), 0 );
        if ( m_options.m_autoplay && m_options.m_screen != "handfresh" )
        {
            // Automatic runs (screenshots): a hand already tapped in.
            for ( const doko::Card &c : doko::parseCards( rules.m_nines ? "CQ HT HT SQ HQ DJ CA SA HA DK C9 S9"
                                                                        : "CQ HT HT SQ HQ DJ CA SA HA DK" ) )
                ++m_handEntry->m_count[ std::find( m_handEntry->m_kinds.begin(), m_handEntry->m_kinds.end(), c ) -
                                        m_handEntry->m_kinds.begin() ];
        }
    }
    HandEntryT            &e     = *m_handEntry;
    const HandEntryLayoutT l     = handEntryLayout( m_ui.fit() );
    const bool             wide  = l.m_wide;
    const int              want  = rules.handSize();
    int                    total = 0;
    for ( const int n : e.m_count )
        total += n;
    if ( e.m_job.valid() && !hold && e.m_job.wait_for( std::chrono::seconds( 0 ) ) == std::future_status::ready )
        e.m_result = e.m_job.get();
    const bool running = e.m_job.valid();

    // The head: back to „Mehr“ (a count that runs goes on and is there when the screen comes again).
    if ( m_ui.toolButton( middleOf( l.m_back ), IconE::CHEVRON_LEFT, "", false, l.m_back.m_w ) )
    {
        m_screen = ScreenE::HOME;
        return;
    }
    const float title = wide ? 30.0f : 36.0f, small = wide ? 17.0f : 20.0f, body = wide ? 19.0f : 23.0f;
    m_ui.draw( m_ui.text( "hand.title" ), l.m_title.m_x, l.m_title.m_y - 2.0f, title, theme::TitleGold, AlignE::LEFT,
               FontE::TITLE );
    const std::string count = m_ui.text( "hand.count", { std::to_string( total ), std::to_string( want ) } );
    m_ui.draw( count, l.m_title.m_x, l.m_title.m_y + title * 1.25f, m_ui.fitted( count, small, l.m_title.m_w ),
               total == want ? theme::MintText : theme::Soft );

    // The cards: every kind once, as large as the panel allows; a tap adds one more, the third takes it out again.
    {
        const Rectangle panel = rectOf( l.m_grid );
        m_ui.glass( panel, 22.0f );
        const std::vector<RectT> boxes =
            bestGrid( static_cast<int>( e.m_kinds.size() ), inset( l.m_grid, 16.0f, 16.0f ), 130.0f, 10.0f );
        for ( size_t i = 0; i < e.m_kinds.size() && i < boxes.size(); ++i )
        {
            const Rectangle box = rectOf( boxes[ i ] );
            const int       n   = e.m_count[ i ];
            m_ui.drawCard( e.m_kinds[ i ], box, n > 0 ? WHITE : Color{ 130, 130, 130, 255 } );
            if ( n > 0 )
            {
                DrawRectangleRoundedLinesEx( { box.x - 2.0f, box.y - 2.0f, box.width + 4.0f, box.height + 4.0f }, 0.14f,
                                             8, 3.0f, theme::Gold );
                const float   rr = wide ? 15.0f : 17.0f;
                const Vector2 c  = { box.x + box.width - rr * 0.6f, box.y + rr * 0.6f };
                DrawCircleV( { c.x + 1.0f, c.y + 2.0f }, rr, Fade( BLACK, 0.3f ) );
                DrawCircleV( c, rr, theme::Gold );
                m_ui.draw( std::to_string( n ), c.x, c.y - rr * 0.62f, rr * 1.2f, theme::GoldInk, AlignE::CENTRE,
                           FontE::SEMIBOLD );
            }
            if ( !running && m_ui.tapped( box ) )
            {
                if ( n < 2 && total < want )
                    ++e.m_count[ i ];
                else
                    e.m_count[ i ] = 0;
                e.m_result.reset();
            }
        }
    }

    // Who leads to the first trick, then „Auswerten“ (the main action) and „Leeren“.
    {
        const RectT ld = l.m_leader;
        m_ui.heading( m_ui.text( "hand.leader" ), ld.m_x + 4.0f, ld.m_y, small, theme::Mute );
        std::vector<std::string> seats;
        for ( int seat = 0; seat < doko::PlayerCount; ++seat )
            seats.push_back( m_ui.text( "seat." + std::to_string( seat ) ) );
        const float segH   = wide ? 52.0f : 64.0f;
        const int   leader = m_ui.segmented( { ld.m_x, ld.m_y + ld.m_h - segH, ld.m_w, segH }, seats, e.m_leader,
                                             !running );
        if ( leader != e.m_leader )
        {
            e.m_leader = leader;
            e.m_result.reset();
        }
        const RectT a    = l.m_actions;
        const float main = ( a.m_w - 12.0f ) * 0.6f;
        m_ui.preferFocus();
        const bool start = m_ui.pill( { a.m_x, a.m_y, main, a.m_h }, m_ui.text( "hand.judge" ), PillE::PRIMARY,
                                      IconE::BULB, total == want && !running ) ||
                           ( m_options.m_autoplay && m_options.m_screen != "handfresh" && total == want && !running &&
                             !e.m_result );
        if ( start )
        {
            std::vector<doko::Card> hand;
            for ( size_t i = 0; i < e.m_kinds.size(); ++i )
                for ( int k = 0; k < e.m_count[ i ]; ++k )
                    hand.push_back( e.m_kinds[ i ] );
            const int           lead = e.m_leader;
            const std::uint64_t seed = e.m_seed++;
            e.m_result.reset();
            // A detached thread rather than std::async: the future of std::async blocks in its destructor, so switching
            // the nines or quitting while it counts would stall the screen until the count ends.
            auto judge = [rules, hand, lead, seed]() { return trainer::adviseHand( rules, hand, lead, Deals, seed ); };
            std::packaged_task<trainer::HandAdviceT()> task( judge );
            e.m_job = task.get_future();
            std::thread( std::move( task ) ).detach();
        }
        if ( m_ui.pill( { a.m_x + main + 12.0f, a.m_y, a.m_w - main - 12.0f, a.m_h }, m_ui.text( "hand.clear" ),
                        PillE::SECONDARY, IconE::TRASH, total > 0 && !running ) )
        {
            std::fill( e.m_count.begin(), e.m_count.end(), 0 );
            e.m_result.reset();
        }
    }

    // The verdict, large: what to say in a normal game (or with a wedding), whether a solo pays, the pattern. While
    // it counts a turning arc; before, what the screen is for. Long verdicts scroll in their panel.
    {
        const Rectangle box = rectOf( l.m_verdict );
        m_ui.glass( box, 22.0f );
        const float pad = 20.0f, w = box.width - 2.0f * pad;
        if ( e.m_job.valid() )
        {
            const Vector2 c = { box.x + box.width * 0.5f, box.y + box.height * 0.42f };
            const float   r = wide ? 34.0f : 42.0f, at = static_cast<float>( std::fmod( m_now * 240.0, 360.0 ) );
            DrawRing( c, r - 7.0f, r, 0.0f, 360.0f, 64, theme::Track );
            DrawRing( c, r - 7.0f, r, at, at + 110.0f, 32, theme::Gold );
            m_ui.drawWrapped( m_ui.text( "hand.busy" ), c.x, c.y + r + 20.0f, w, wide ? 24.0f : 28.0f, theme::Cream,
                              AlignE::CENTRE, FontE::SEMIBOLD );
            m_ui.drawWrapped( m_ui.text( "hand.busy.sub", { std::to_string( Deals ) } ), c.x,
                              c.y + r + 24.0f + ( wide ? 34.0f : 40.0f ), w, small, theme::Soft, AlignE::CENTRE );
        }
        else if ( !e.m_result )
        {
            m_ui.icon( IconE::HAND_FINGER, { box.x + pad + 20.0f, box.y + pad + 20.0f }, 40.0f, theme::GoldText );
            m_ui.drawWrapped( m_ui.text( "hand.about" ), box.x + pad + 56.0f, box.y + pad, w - 56.0f, body,
                              theme::Soft );
        }
        else
        {
            const trainer::HandAdviceT &a = *e.m_result;
            // The party: a Kreuz-Dame in the hand is Re.
            int queens = 0;
            for ( size_t i = 0; i < e.m_kinds.size(); ++i )
                queens += e.m_kinds[ i ] == doko::Card{ doko::SuitE::CLUBS, doko::RankE::QUEEN } ? e.m_count[ i ] : 0;
            const std::string party = m_ui.text( queens > 0 ? "party.0" : "party.1" );
            std::string       verdict, detail, soloVerdict, soloDetail;
            double            normal = 0.0; // the best without a solo
            if ( a.m_wedding )
            {
                normal  = std::max( a.m_evPass, a.m_evNo90 );
                verdict = m_ui.text( a.m_evPass >= a.m_evNo90 ? "hand.say_wedding" : "hand.say_silent" );
                detail  = m_ui.text( "hand.wedding", { points( a.m_evPass ), points( a.m_evNo90 ) } );
            }
            else
            {
                normal = std::max( { a.m_evPass, a.m_evCall, a.m_evNo90 } );
                // An announcement only when it brings clearly more (a quarter point: the noise of the count).
                const std::string key = a.m_evNo90 >= normal - 1e-9 && a.m_evNo90 > a.m_evPass + 0.25 ? "hand.say_no90"
                                        : a.m_evCall >= normal - 1e-9 && a.m_evCall > a.m_evPass + 0.25
                                            ? "hand.say_call"
                                            : "hand.say_none";
                verdict = m_ui.text( key, { party } );
                detail  = m_ui.text( "hand.normal",
                                     { party, points( a.m_evPass ), points( a.m_evCall ), points( a.m_evNo90 ) } );
            }
            if ( a.m_hasSolo )
            {
                soloVerdict = m_ui.text( a.m_evSolo > normal + 0.5 ? "hand.solo_yes" : "hand.solo_no" );
                soloDetail  = m_ui.text( "hand.solo", { m_ui.text( soloName( a.m_solo ) ), points( a.m_evSolo ) } );
            }
            else
                soloDetail = m_ui.text( "hand.no_solo" );
            const std::string pattern = m_ui.text( "hand.pattern", { std::to_string( a.m_trumps ),
                                                                     std::to_string( a.m_high ),
                                                                     std::to_string( a.m_aces ),
                                                                     std::to_string( a.m_missing ) } );
            const float big = wide ? 26.0f : 30.0f;
            const RectT view = inset( l.m_verdict, 6.0f, 6.0f );
            m_ui.beginScroll( rectOf( view ), e.m_height, e.m_scroll );
            const float start = box.y + pad + e.m_scroll;
            float       y     = start;
            const float x     = box.x + pad;
            m_ui.heading( m_ui.text( a.m_wedding ? "hand.head.wedding" : "hand.head.normal" ), x, y, small,
                          theme::Mute );
            y += small + 10.0f;
            y += m_ui.drawWrapped( verdict, x, y, w, big, theme::TitleGold, AlignE::LEFT, FontE::TITLE ) + 6.0f;
            y += m_ui.drawWrapped( detail, x, y, w, body, theme::Soft ) + 18.0f;
            DrawRectangleRec( { x, y - 9.0f, w, 1.0f }, theme::Line );
            m_ui.heading( m_ui.text( "hand.head.solo" ), x, y, small, theme::Mute );
            y += small + 10.0f;
            if ( !soloVerdict.empty() )
                y += m_ui.drawWrapped( soloVerdict, x, y, w, big, theme::Cream, AlignE::LEFT, FontE::TITLE ) + 6.0f;
            y += m_ui.drawWrapped( soloDetail, x, y, w, body, theme::Soft ) + 18.0f;
            DrawRectangleRec( { x, y - 9.0f, w, 1.0f }, theme::Line );
            m_ui.heading( m_ui.text( "hand.head.pattern" ), x, y, small, theme::Mute );
            y += small + 10.0f;
            y += m_ui.drawWrapped( pattern, x, y, w, body, theme::Cream ) + 10.0f;
            y += m_ui.drawWrapped( m_ui.text( "ui.bots_note" ), x, y, w, small, theme::Mute ) + pad;
            e.m_height = y - start + pad - 6.0f;
            m_ui.endScroll( e.m_scroll );
        }
    }
    if ( wide && m_ui.hintsShown() )
        m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.press" ) },
                         { {}, { m_ui.text( "key.arrows" ), m_ui.text( "key.tab" ) }, m_ui.text( "hint.move" ) },
                         { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "hint.back" ) } },
                       l.m_hint.m_x );
}

} // namespace app
