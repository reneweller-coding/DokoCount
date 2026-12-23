/** @file Review.cpp
 *  @brief The review of a game (Auswertung; docs/PLAN_1.4.md section 4): the strong bot reckons the player's cards
 *         again, then the costly ones are listed with the better card, the cost and the reason.
 *
 *  In landscape the list stands at the left and the position („Stelle“) of the card chosen beside it at the same
 *  time: the opponents' medallions with their parties as the player knew them, the trick, the hand of that moment as
 *  a fan with the better cards raised, and at the right the decision with its reason, „Stich zurück“ and „Stich
 *  weiter“ through the tricks before, and „Von hier neu spielen“ (a practice position that counts nowhere). Before
 *  a card is chosen the first one is shown. In portrait the list is a page and the position a page of its own.
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include <algorithm>
#include <cmath>

namespace app
{

std::string App::reviewSeatName( int seat ) const
{
    if ( seat == 0 || !m_reviewRound )
        return m_ui.text( "seat." + std::to_string( seat ) );
    const int who = m_reviewRound->characterAt( seat );
    return who < 0 ? m_ui.text( "seat." + std::to_string( seat ) )
                   : m_ui.text( std::string( "char." ) + doko::character( who ).m_id );
}

void App::reviewScreen()
{
    const ReviewLayoutT l    = reviewLayout( m_ui.fit() );
    const bool          wide = l.m_wide;
    const bool          list = !m_review || wide || m_reviewPick < 0;
    // The head: the round back button (in portrait from a position back to the list), the title, the summary.
    if ( m_ui.toolButton( middleOf( l.m_back ), IconE::CHEVRON_LEFT, "", false, l.m_back.m_w ) )
    {
        if ( !list )
            m_reviewPick = -1;
        else
            m_screen = m_reviewBack;
        return;
    }
    const float       size  = wide ? 30.0f : 36.0f, small = wide ? 17.0f : 20.0f;
    const std::string title = m_ui.text( "review.title" );
    m_ui.draw( title, l.m_title.m_x, l.m_title.m_y - 2.0f, size, theme::TitleGold, AlignE::LEFT, FontE::TITLE );
    if ( m_review )
    {
        const trainer::GameReviewT &r       = *m_review;
        const long                  tenths  = std::lround( r.m_total * 10.0 );
        const std::string           summary = m_ui.text(
            "review.summary", { std::to_string( r.m_decisions ), std::to_string( r.m_moves.size() ),
                                std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 ) } );
        m_ui.draw( summary, l.m_title.m_x, l.m_title.m_y + size * 1.25f, m_ui.fitted( summary, small, l.m_title.m_w ),
                   theme::Soft );
    }
    if ( wide && m_ui.hintsShown() )
        m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.open" ) },
                         { {}, { m_ui.text( "key.arrows" ), m_ui.text( "key.tab" ) }, m_ui.text( "hint.move" ) },
                         { { PadE::L1, PadE::R1 }, {}, m_ui.text( "hint.trick" ) },
                         { { PadE::L2, PadE::R2 }, { m_ui.text( "key.pages" ) }, m_ui.text( "hint.page" ) },
                         { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "hint.back" ) } },
                       l.m_hint.m_x );

    if ( !m_review )
    {
        // The waiting state: a turning gold arc and the line; the review runs on the next frame (--screen freewait
        // holds it here, for pictures).
        const RectT     whole = l.m_whole;
        const float     pw    = std::min( wide ? 600.0f : whole.m_w, whole.m_w ), ph = wide ? 236.0f : 300.0f;
        const Rectangle box   = { whole.m_x + ( whole.m_w - pw ) * 0.5f, whole.m_y + ( whole.m_h - ph ) * 0.38f, pw,
                                  ph };
        m_ui.glass( box, 22.0f, GlassE::FLOATING );
        const Vector2 c = { box.x + box.width * 0.5f, box.y + ( wide ? 62.0f : 78.0f ) };
        const float   r = wide ? 34.0f : 42.0f, a = static_cast<float>( std::fmod( m_now * 240.0, 360.0 ) );
        DrawRing( c, r - 7.0f, r, 0.0f, 360.0f, 64, theme::Track );
        DrawRing( c, r - 7.0f, r, a, a + 110.0f, 32, theme::Gold );
        float y = c.y + r + 22.0f;
        y += m_ui.drawWrapped( m_ui.text( "review.wait" ), c.x, y, box.width - 60.0f, wide ? 24.0f : 28.0f,
                               theme::Cream, AlignE::CENTRE, FontE::SEMIBOLD ) +
             8.0f;
        m_ui.drawWrapped( m_ui.text( "review.wait.sub" ), c.x, y, box.width - 60.0f, small, theme::Soft,
                          AlignE::CENTRE );
        if ( m_options.m_autoplay && m_options.m_screen == "freewait" )
            return;
        static int waited = 0;
        if ( ++waited >= 2 )
        {
            waited   = 0;
            m_review = trainer::reviewGame( *m_reviewGame, 0, 60, 4242 );
            // A counted free game still waiting for the error profile goes in now.
            auto      &pending = m_progress.m_profilePending;
            const auto it      = std::find( pending.begin(), pending.end(), m_reviewQueued );
            if ( !m_reviewQueued.empty() && it != pending.end() )
            {
                pending.erase( it );
                trainer::addReview( m_progress, *m_review );
                trainer::storeMistakes( m_progress.m_mistakes, *m_review, m_reviewQueued, today() );
                save();
            }
        }
        return;
    }

    const trainer::GameReviewT &r = *m_review;
    if ( r.m_moves.empty() && m_reviewPick < 0 )
    {
        // A clean game: a panel with a mint ring and a tick, the note how it was reckoned, and back.
        const RectT     whole = l.m_whole;
        const float     pw    = std::min( wide ? 640.0f : whole.m_w, whole.m_w ), inner = pw - 64.0f;
        const float     noteH = m_ui.measureWrapped( m_ui.text( "review.note" ), inner, small );
        const float     pillH = wide ? 56.0f : 72.0f;
        const float     ph = 112.0f + ( wide ? 40.0f : 48.0f ) + 16.0f + noteH + 24.0f + 2.0f * pillH + 12.0f + 32.0f;
        const Rectangle box = { whole.m_x + ( whole.m_w - pw ) * 0.5f,
                                whole.m_y + std::max( 0.0f, ( whole.m_h - ph ) * 0.38f ), pw, ph };
        m_ui.glass( box, 22.0f, GlassE::FLOATING );
        const Vector2 c = { box.x + box.width * 0.5f, box.y + 64.0f };
        DrawCircleV( c, 40.0f, Fade( theme::Mint, 0.18f ) );
        DrawRing( c, 34.0f, 40.0f, 0.0f, 360.0f, 64, theme::Mint );
        m_ui.icon( IconE::CHECK, c, 40.0f, theme::MintText );
        float y = box.y + 124.0f;
        y += m_ui.drawWrapped( m_ui.text( "review.clean" ), c.x, y, inner, wide ? 26.0f : 30.0f, theme::Cream,
                               AlignE::CENTRE, FontE::TITLE ) +
             16.0f;
        y += m_ui.drawWrapped( m_ui.text( "review.note" ), c.x, y, inner, small, theme::Soft, AlignE::CENTRE ) + 24.0f;
        const float bw = std::min( 320.0f, inner );
        // The tricks can be looked through all the same, to ask why the others played what they did.
        if ( m_ui.pill( { c.x - bw * 0.5f, y, bw, pillH }, m_ui.text( "review.look" ), PillE::SECONDARY, IconE::EYE ) )
        {
            m_reviewPick  = 0;
            m_reviewTrick = 0;
            return;
        }
        y += pillH + 12.0f;
        m_ui.preferFocus();
        if ( m_ui.pill( { c.x - bw * 0.5f, y, bw, pillH }, m_ui.text( "ui.back" ), PillE::PRIMARY,
                        IconE::CHEVRON_LEFT ) ||
             ( m_options.m_autoplay && m_options.m_screen.rfind( "free", 0 ) != 0 && m_now > m_autoAt ) )
        {
            m_autoAt = m_now + pause( 0.05, 1.0 );
            m_screen = m_reviewBack;
        }
        return;
    }

    if ( wide )
    {
        reviewList( l );
        if ( m_screen == ScreenE::REVIEW )
            reviewStelle( l, m_reviewPick >= 0 ? m_reviewPick : 0 );
    }
    else if ( m_reviewPick < 0 || ( m_reviewPick > 0 && m_reviewPick >= static_cast<int>( r.m_moves.size() ) ) )
        reviewList( l );
    else
        reviewStelle( l, m_reviewPick );
    // A lesson's game in the autoplay: the review is looked at, then it goes back.
    if ( m_screen == ScreenE::REVIEW && m_options.m_autoplay && m_options.m_screen.rfind( "free", 0 ) != 0 &&
         m_now > m_autoAt )
    {
        m_autoAt = m_now + pause( 0.05, 1.0 );
        m_screen = m_reviewBack;
    }
}

void App::reviewList( const ReviewLayoutT &l )
{
    const trainer::GameReviewT &r     = *m_review;
    const bool                  wide  = l.m_wide;
    const float                 label = wide ? 19.0f : 23.0f, small = wide ? 16.0f : 20.0f;
    const float                 cardW = wide ? 44.0f : 62.0f, cardH = cardW * CardRatio, pad = 12.0f;
    const int                   shown = m_reviewPick >= 0 ? m_reviewPick : wide ? 0 : -1;
    RectT                       view  = l.m_list;
    if ( wide )
    {
        m_ui.glass( rectOf( view ), 22.0f );
        view = inset( view, 10.0f, 10.0f );
    }
    m_ui.beginScroll( rectOf( view ), m_reviewHeight, m_reviewScroll );
    const float start = view.m_y + m_reviewScroll;
    float       y     = start;
    const char *const top = r.m_moves.empty() ? "review.clean" : wide ? "review.choose" : "review.tap";
    y += m_ui.drawWrapped( m_ui.text( top ), view.m_x + 6.0f, y + 4.0f, view.m_w - 12.0f, small, theme::Soft ) +
         14.0f;
    for ( size_t i = 0; i < r.m_moves.size(); ++i )
    {
        const trainer::ReviewMoveT &m      = r.m_moves[ i ];
        const long                  tenths = std::lround( m.m_loss * 10.0 );
        const std::string           cost =
            m_ui.text( "review.cost_short", { std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 ) } );
        const std::string head   = m_ui.text( "review.trick_head", { std::to_string( m.m_trick + 1 ) } );
        const std::string line   = m_ui.text( "review.row", { cardName( m.m_played ), cardName( m.m_best ) } );
        const std::string reason = reviewReason( m );
        const float       tx     = view.m_x + pad + 2.0f * cardW + 10.0f + 14.0f;
        const float       tw     = view.m_x + view.m_w - pad - tx;
        const float       chipH  = wide ? 32.0f : 36.0f;
        const float       why    = reason.empty() ? 0.0f : 4.0f + drawLines( m_ui, reason, 0, 0, tw, small, BLANK, 3,
                                                                              false );
        const float       textH  = chipH + 4.0f + drawLines( m_ui, line, 0, 0, tw, label, BLANK, 2, false ) + why;
        const Rectangle row = { view.m_x, y, view.m_w, 2.0f * pad + std::max( cardH, textH ) };
        if ( static_cast<int>( i ) == std::max( shown, 0 ) )
            m_ui.preferFocus();
        const bool chosen = static_cast<int>( i ) == shown;
        const bool hit    = m_ui.card( row, 16.0f, chosen ? GlassE::GOLDEN : GlassE::PLAIN );
        // In landscape the gamepad's focus on a row shows its position at once.
        if ( wide && m_ui.focused() && m_reviewPick != static_cast<int>( i ) )
        {
            m_reviewPick  = static_cast<int>( i );
            m_reviewTrick = m.m_trick;
            m_reviewWhy   = -1;
        }
        if ( chosen )
            DrawRectangleRoundedLinesEx( row, 2.0f * 16.0f / std::min( row.width, row.height ), 12, 2.0f,
                                         Fade( theme::Gold, 0.7f ) );
        // The card played and the better one with a gold rim.
        const Rectangle played = { row.x + pad, row.y + pad, cardW, cardH };
        const Rectangle better = { played.x + cardW + 10.0f, played.y, cardW, cardH };
        m_ui.drawCard( m.m_played, played, Color{ 200, 200, 200, 255 } );
        m_ui.drawCard( m.m_best, better );
        DrawRectangleRoundedLinesEx( { better.x - 2.0f, better.y - 2.0f, better.width + 4.0f, better.height + 4.0f },
                                     0.16f, 8, 2.5f, theme::Gold );
        float ty = row.y + pad;
        m_ui.heading( head, tx, ty + ( chipH - small ) * 0.5f, small, chosen ? theme::GoldText : theme::Mute );
        m_ui.chip( row.x + row.width - pad, ty, cost, IconE::NONE, ChipE::AMBER, AlignE::RIGHT, chipH );
        ty += chipH + 4.0f;
        ty += drawLines( m_ui, line, tx, ty, tw, label, theme::Cream, 2 );
        if ( !reason.empty() )
            drawLines( m_ui, reason, tx, ty + 4.0f, tw, small, theme::Soft, 3 );
        if ( hit || ( i == 0 && m_reviewPick < 0 && m_options.m_autoplay &&
                      ( m_options.m_screen == "freestelle" || m_options.m_screen == "freepractice" ||
                        m_options.m_screen == "freewarum" ) &&
                      m_now > m_autoAt ) )
        {
            m_autoAt      = m_now + pause( 0.05, 7.0 );
            m_reviewPick  = static_cast<int>( i );
            m_reviewTrick = m.m_trick;
            m_reviewWhy   = -1;
        }
        y += row.height + 10.0f;
    }
    // How it was reckoned.
    y += 4.0f + m_ui.drawWrapped( m_ui.text( "review.note" ), view.m_x + 6.0f, y + 4.0f, view.m_w - 12.0f, small,
                                  theme::Mute ) +
         8.0f;
    m_reviewHeight = y - start;
    m_ui.endScroll( m_reviewScroll );
}

void App::reviewStelle( const ReviewLayoutT &l, int pick )
{
    const doko::Game           &game  = *m_reviewGame;
    const int                   count = static_cast<int>( game.tricks().size() );
    // Without a costly card the tricks are looked through alone: the decision lies behind the last one.
    const bool                  clean = m_review->m_moves.empty();
    trainer::ReviewMoveT        none;
    none.m_trick = count;
    const trainer::ReviewMoveT &m     = clean ? none : m_review->m_moves[ pick ];
    const bool                  wide  = l.m_wide;
    const bool                  mine  = m_reviewPick == pick; // chosen (else the first is shown before a choice)
    const float                 label = wide ? 19.0f : 23.0f, small = wide ? 16.0f : 20.0f, body = wide ? 18.0f : 22.0f;
    // The places in order: the tricks before, the decision, then its trick and the later ones as they went.
    const int last = clean ? count - 1 : count;
    if ( mine )
        m_reviewTrick = std::clamp( m_reviewTrick, 0, last );
    const int  place      = mine ? m_reviewTrick : std::min( m.m_trick, last );
    const bool atMove     = !clean && place == m.m_trick;
    const int  shownTrick = place > m.m_trick ? place - 1 : place;
    const doko::Game at         = trainer::gameAt( game, atMove ? m.m_card : shownTrick * doko::PlayerCount );
    const std::string where     = m_ui.text( atMove                ? "review.at_move"
                                             : place < m.m_trick && !clean ? "review.at_trick"
                                                                   : "review.whole_trick",
                                             { std::to_string( shownTrick + 1 ), std::to_string( m.m_trick + 1 ) } );
    m_ui.draw( where, l.m_where.m_x + ( wide ? 0.0f : 4.0f ), l.m_where.m_y + 2.0f,
               m_ui.fitted( where, wide ? 21.0f : 25.0f, l.m_where.m_w, FontE::SEMIBOLD ),
               atMove ? theme::GoldText : theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );

    // The opponents: medallion, name, the party as the player knew it then.
    const doko::PartyView view( at, 0 );
    const float           r = l.m_medalR;
    for ( int seat = 1; seat < doko::PlayerCount; ++seat )
    {
        const Vector2 c   = middleOf( l.m_seat[ seat ] );
        const int     who = m_reviewRound ? m_reviewRound->characterAt( seat ) : -1;
        drawCharacterMedal( c, who, r );
        if ( who < 0 )
            m_ui.draw( m_ui.text( "seat." + std::to_string( seat ) ).substr( 0, 1 ), c.x, c.y - r * 0.5f, r,
                       theme::GoldText, AlignE::CENTRE, FontE::SEMIBOLD );
        const std::string                 name  = reviewSeatName( seat );
        const std::optional<doko::PartyE> p     = view.partyOf( seat );
        const std::string party = p ? m_ui.text( "party." + std::to_string( static_cast<int>( *p ) ) ) : "";
        const Color       ink   = p && *p == doko::PartyE::RE ? theme::GoldText : theme::Kontra;
        const float       ns    = wide ? 18.0f : 22.0f, ps = wide ? 16.0f : 19.0f;
        if ( seat == 2 )
        {
            const float x = c.x + r + 12.0f;
            m_ui.draw( name, x, c.y - ns * ( party.empty() ? 0.6f : 1.1f ), ns, theme::Cream, AlignE::LEFT,
                       FontE::SEMIBOLD );
            if ( !party.empty() )
                m_ui.draw( party, x, c.y + 2.0f, ps, ink, AlignE::LEFT, FontE::MEDIUM );
        }
        else
        {
            const float room = ( wide ? 96.0f : 110.0f ) - 8.0f;
            m_ui.draw( name, c.x, c.y + r + 6.0f, m_ui.fitted( name, ns, room, FontE::SEMIBOLD ), theme::Cream,
                       AlignE::CENTRE, FontE::SEMIBOLD );
            if ( !party.empty() )
                m_ui.draw( party, c.x, c.y + r + 8.0f + ns, ps, ink, AlignE::CENTRE, FontE::MEDIUM );
        }
    }

    // The trick: at the decision the cards before the player's, else the whole trick with its winner glowing; the
    // leading card has its gold rim.
    const doko::TrickT     &trick = game.tricks()[ shownTrick ];
    const CrossT            cross = crossLayout( l.m_trick, l.m_trickW );
    std::vector<doko::Card> cards = atMove ? m.m_before
                                           : std::vector<doko::Card>( trick.m_cards.begin(), trick.m_cards.end() );
    for ( size_t i = 0; i < cards.size() && i < doko::PlayerCount; ++i )
    {
        const int seat = ( trick.m_leader + static_cast<int>( i ) ) % doko::PlayerCount;
        drawCardTurned( m_ui, cards[ i ], rectOf( cross.m_card[ seat ] ), cross.m_angle[ seat ], WHITE,
                        i == 0 ? 3.0f : 0.0f, !atMove && seat == trick.m_winner ? 1.0f : 0.0f );
        // A card of another player tells why it was played; a second tap closes that again.
        const int  card = shownTrick * doko::PlayerCount + static_cast<int>( i );
        const bool ask  = m_options.m_autoplay && m_options.m_screen == "freewarum" && mine && m_reviewWhy < 0 &&
                         m_now > m_autoAt;
        if ( seat != 0 && ( m_ui.tapped( rectOf( cross.m_card[ seat ] ) ) || ask ) )
        {
            m_reviewPick  = pick;
            m_reviewTrick = place;
            m_reviewWhy   = m_reviewWhy == card ? -1 : card;
            m_reviewPlayed.reset();
        }
        if ( m_reviewWhy == card )
        {
            const RectT c = cross.m_card[ seat ];
            m_ui.icon( IconE::HELP, { c.m_x + c.m_w * 0.5f, c.m_y + c.m_h * 0.5f }, c.m_w * 0.5f, theme::GoldText );
        }
    }
    if ( atMove && cards.empty() )
    {
        const Vector2 c = middleOf( l.m_trick );
        m_ui.chip( c.x, c.y - 18.0f, m_ui.text( "review.your_lead" ), IconE::HAND_FINGER, ChipE::NEUTRAL,
                   AlignE::CENTRE, wide ? 34.0f : 40.0f );
    }

    // The hand of that moment: at the decision the better cards raised and the ones not allowed dimmed.
    {
        const std::vector<doko::Card> &hand = at.hand( 0 );
        std::vector<bool>              raised;
        std::vector<doko::Card>        marked = { m.m_best };
        marked.insert( marked.end(), m.m_alsoGood.begin(), m.m_alsoGood.end() );
        for ( const doko::Card &c : hand )
        {
            const auto it = std::find( marked.begin(), marked.end(), c );
            raised.push_back( atMove && it != marked.end() );
            if ( atMove && it != marked.end() )
                marked.erase( it ); // one copy of a card is enough
        }
        const RectT area = { l.m_hand.m_x, l.m_hand.m_y + 26.0f, l.m_hand.m_w, l.m_hand.m_h - 26.0f };
        const FanT  fan  = fanLayout( static_cast<int>( hand.size() ), area, l.m_widest, l.m_narrowest );
        freeHand( hand, fan, atMove ? at.legal() : std::vector<doko::Card>(), raised, at, nullptr, false, true );
    }

    // The decision: the card played and the better one, the ones nearly as good, the cost, the reason. Before the
    // decision: whose the trick was.
    {
        const Rectangle box = rectOf( l.m_info );
        m_ui.glass( box, 22.0f );
        const float pad = wide ? 18.0f : 20.0f;
        float       x = box.x + pad, y = box.y + pad, w = box.width - 2.0f * pad;
        if ( m_reviewWhy >= 0 )
            reviewWhyPanel( box, wide );
        else if ( atMove )
        {
            m_ui.heading( m_ui.text( "review.decision" ), x, y, small, theme::Mute );
            y += small + 12.0f;
            const float cw = wide ? 62.0f : 74.0f, ch = cw * CardRatio;
            // The two cards, with their words below; in portrait the texts stand right of them.
            const Rectangle played = { x, y, cw, ch }, better = { x + cw + 14.0f, y, cw, ch };
            m_ui.drawCard( m.m_played, played, Color{ 200, 200, 200, 255 } );
            m_ui.drawCard( m.m_best, better );
            DrawRectangleRoundedLinesEx(
                { better.x - 2.0f, better.y - 2.0f, better.width + 4.0f, better.height + 4.0f }, 0.16f, 8, 2.5f,
                theme::Gold );
            m_ui.draw( m_ui.text( "review.played_label" ), played.x + cw * 0.5f, y + ch + 6.0f, small, theme::Mute,
                       AlignE::CENTRE, FontE::MEDIUM );
            m_ui.draw( m_ui.text( "review.better_label" ), better.x + cw * 0.5f, y + ch + 6.0f, small,
                       theme::GoldText, AlignE::CENTRE, FontE::MEDIUM );
            if ( wide )
                y += ch + small + 18.0f;
            else
            {
                x = better.x + cw + 24.0f;
                w = box.x + box.width - pad - x;
            }
            std::string others;
            for ( const doko::Card &c : m.m_alsoGood )
                others += ( others.empty() ? "" : ", " ) + cardName( c );
            const std::string best = cardName( m.m_best ) + ( others.empty() ? "" : " " + m_ui.text( "review.also",
                                                                                                    { others } ) );
            const long tenths = std::lround( m.m_loss * 10.0 );
            const std::string cost =
                m_ui.text( "review.cost", { std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 ),
                                            std::to_string( static_cast<int>( m.m_augen + 0.5 ) ) } );
            y += m_ui.drawWrapped( m_ui.text( "review.played", { cardName( m.m_played ), best } ), x, y, w, label,
                                   theme::Cream, AlignE::LEFT, FontE::MEDIUM ) +
                 6.0f;
            y += m_ui.drawWrapped( cost, x, y, w, body, theme::AmberText ) + 8.0f;
            const std::string reason = reviewReason( m );
            if ( !reason.empty() )
                y += m_ui.drawWrapped( reason, x, y, w, body, theme::GoldText, AlignE::LEFT, FontE::SEMIBOLD ) + 8.0f;
            if ( !m_reviewRound )
                y += m_ui.drawWrapped( m_ui.text( "review.replay_free" ), x, y, w, small, theme::Soft ) + 8.0f;
            // Where there is room: that the cards of the others tell their reason too.
            const std::string ask = m_ui.text( "review.ask" );
            if ( !m.m_before.empty() && y + m_ui.measureWrapped( ask, w, small ) <= box.y + box.height - pad )
                m_ui.drawWrapped( ask, x, y, w, small, theme::Mute );
        }
        else
        {
            m_ui.heading( m_ui.text( clean                ? "review.trick"
                                     : place < m.m_trick ? "review.earlier"
                                                         : "review.after" ),
                          x, y, small, theme::Mute );
            y += small + 12.0f;
            y += m_ui.drawWrapped( m_ui.text( "review.trick_won", { std::to_string( shownTrick + 1 ),
                                                                    reviewSeatName( trick.m_winner ),
                                                                    std::to_string( trick.points() ) } ),
                                   x, y, w, label, theme::Cream, AlignE::LEFT, FontE::MEDIUM ) +
                 8.0f;
            y += m_ui.drawWrapped( m_ui.text( "review.ask" ), x, y, w, body, theme::Soft ) + 8.0f;
            m_ui.drawWrapped( m_ui.text( "review.browse" ), x, y, w, small, theme::Mute );
        }
    }

    // Through the tricks before, and back to the card; the first press on the card shown before a choice chooses it.
    static bool browsed = false; // the autoplay of "freestelle" looks at the trick before once
    const float pillH   = l.m_tools.m_h;
    const float half    = ( l.m_tools.m_w - 12.0f ) * 0.5f;
    const float text    = wide ? 18.0f : 22.0f;
    // L1 and R1 step through the tricks too.
    const bool  back    = m_ui.pill( { l.m_tools.m_x, l.m_tools.m_y, half, pillH }, m_ui.text( "review.prev" ),
                                     PillE::SECONDARY, IconE::CHEVRON_LEFT, place > 0, text ) ||
                      ( m_ui.shoulder() < 0 && place > 0 ) ||
                      ( m_options.m_autoplay && m_options.m_screen == "freestelle" && !browsed && mine &&
                        place > 0 && m_now > m_autoAt + 0.5 );
    const bool on = m_ui.pill( { l.m_tools.m_x + half + 12.0f, l.m_tools.m_y, half, pillH },
                               m_ui.text( "review.next" ), PillE::SECONDARY, IconE::CHEVRON_RIGHT, place < last,
                               text ) ||
                    ( m_ui.shoulder() > 0 && place < last );
    if ( back || on )
    {
        if ( !mine )
        {
            m_reviewPick  = pick;
            m_reviewTrick = m.m_trick;
        }
        browsed = browsed || back;
        m_reviewTrick = std::clamp( m_reviewTrick + ( back ? -1 : 1 ), 0, last );
        m_reviewWhy   = -1;
    }
    // Play on from here: only a free game has a round to play on in, and only a costly card is a place to start.
    if ( m_reviewRound && !clean )
    {
        if ( m_ui.pill( rectOf( l.m_replay ), m_ui.text( "review.replay" ), PillE::PRIMARY, IconE::REFRESH ) ||
             ( m_options.m_autoplay && m_options.m_screen == "freepractice" && mine && m_now > m_autoAt + 0.5 ) )
            startPractice( m );
    }
    else if ( !wide )
    {
        if ( m_ui.pill( rectOf( l.m_replay ), m_ui.text( "review.list" ), PillE::SECONDARY, IconE::CHEVRON_LEFT ) )
            m_reviewPick = -1;
    }
}

void App::reviewWhyPanel( Rectangle box, bool wide )
{
    const float pad = wide ? 18.0f : 20.0f, small = wide ? 16.0f : 20.0f, label = wide ? 19.0f : 23.0f;
    const float body = wide ? 18.0f : 22.0f, x = box.x + pad, w = box.width - 2.0f * pad;
    float       y = box.y + pad;
    m_ui.heading( m_ui.text( "why.title" ), x, y, small, theme::Mute );
    y += small + 12.0f;
    const doko::TrickT &trick = m_reviewGame->tricks()[ m_reviewWhy / doko::PlayerCount ];
    const int           pos   = m_reviewWhy % doko::PlayerCount;
    const int           seat  = ( trick.m_leader + pos ) % doko::PlayerCount;
    const int           who   = m_reviewRound ? m_reviewRound->characterAt( seat ) : -1;
    const std::string   name  = reviewSeatName( seat );
    // Who: medallion, name and party (the game is over, nothing is given away).
    const float r = wide ? 22.0f : 26.0f;
    const float tx = who >= 0 ? x + 2.0f * r + 12.0f : x;
    if ( who >= 0 )
        drawCharacterMedal( { x + r, y + r }, who, r );
    const doko::PartyE party = m_reviewGame->partyOf( seat );
    m_ui.draw( name, tx, y + 2.0f, label, theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
    m_ui.draw( m_ui.text( "party." + std::to_string( static_cast<int>( party ) ) ), tx, y + label * 1.25f, small,
               party == doko::PartyE::RE ? theme::GoldText : theme::Kontra, AlignE::LEFT, FontE::MEDIUM );
    y += 2.0f * r + 14.0f;
    if ( !m_reviewPlayed )
    {
        // Reckoned on the frame after this one, so that the panel answers the tap at once.
        m_ui.drawWrapped( m_ui.text( "why.wait" ), x, y, w, body, theme::Soft );
        static int asked = -1;
        if ( asked == m_reviewWhy )
        {
            m_reviewPlayed = trainer::explainPlayed( *m_reviewGame, m_reviewWhy, 100, 4243 + m_reviewWhy );
            asked          = -1;
        }
        else
            asked = m_reviewWhy;
        return;
    }
    const trainer::PlayedT &p    = *m_reviewPlayed;
    const long              cost = std::lround( p.m_loss * 10.0 );
    static const char *const Keys[] = { "why.forced", "why.best", "why.same", "why.worse" };
    y += m_ui.drawWrapped( m_ui.text( Keys[ static_cast<int>( p.m_kind ) ],
                                      { name, cardName( p.m_played ), cardName( p.m_best ),
                                        std::to_string( cost / 10 ) + "," + std::to_string( cost % 10 ) } ),
                           x, y, w, label, theme::Cream, AlignE::LEFT, FontE::MEDIUM ) +
         8.0f;
    if ( trainer::hasPrinciple( p.m_why ) )
        y += m_ui.drawWrapped( m_ui.text( "other." + p.m_why.m_key.substr( 8 ), // without "tip.why."
                                          { cardName( p.m_why.m_best ), cardName( p.m_why.m_next ),
                                            std::to_string( p.m_why.m_percent ),
                                            m_ui.text( "suit." + std::to_string( p.m_why.m_suit ) ) } ),
                               x, y, w, body, theme::GoldText, AlignE::LEFT, FontE::SEMIBOLD ) +
             8.0f;
    else if ( p.m_kind != trainer::PlayedE::FORCED )
        y += m_ui.drawWrapped( m_ui.text( "why.none" ), x, y, w, body, theme::Soft ) + 8.0f;
    if ( p.m_kind != trainer::PlayedE::FORCED )
        m_ui.drawWrapped( m_ui.text( "why.note", { name } ), x, y, w, small, theme::Mute );
}

} // namespace app
