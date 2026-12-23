/** @file Game.h
 *  @brief One game of Doppelkopf: the deal, the parties, the tricks, the announcements and the scoring.
 *
 *  After the TSR of the DDV (Stand 21.02.2026): parties 2.4, wedding 4.4, play 5.1 to 5.3, announcements 6,
 *  scoring 7. Without nines (the default) the announcement deadlines move with the hand: an announcement needs as
 *  many cards fewer in the hand as the hand is smaller (Re or Kontra with 9 of 10 cards instead of 11 of 12).
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Card.h"
#include "doko_core/Rng.h"
#include "doko_core/Rules.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace doko
{

/** The two parties (TSR 2.4.2). */
enum class PartyE : std::uint8_t
{
    RE,    ///< the players with the Kreuz-Damen, or the soloist
    KONTRA ///< the others
};

/** @brief The other party.
 *  @param[in] party a party
 *  @return the opposing one
 */
constexpr PartyE other( PartyE party )
{
    return party == PartyE::RE ? PartyE::KONTRA : PartyE::RE;
}

/** How a game came about (TSR 4). */
enum class ContractE : std::uint8_t
{
    NORMAL,         ///< Normalspiel: the two Kreuz-Damen against the others
    WEDDING,        ///< angemeldete Hochzeit: the first other player to take a trick in tricks 1 to 3 is the partner
    SILENT_WEDDING, ///< stille Hochzeit: both Kreuz-Damen in one hand, played and scored as a Karo solo (TSR 4.4.5)
    SOLO,           ///< a solo: the soloist against the three others
    POVERTY         ///< house rule Armut: who handed the trumps over and who took them against the two others
};

/** The exchange of an Armut (house rule): the trumps handed over and the cards returned for them. */
struct PovertyT
{
    int               m_poor  = -1; ///< who had few trumps, -1: no Armut
    int               m_taker = -1; ///< who took them, -1 while nobody has
    std::vector<Card> m_given;      ///< the trumps handed over
    std::vector<Card> m_back;       ///< the cards returned, as many
};

/** The announcements of a party, each including the ones below (TSR 6, 6.4.3). */
enum class CallE : std::uint8_t
{
    NONE,  ///< nothing said
    PARTY, ///< "Re" or "Kontra"
    NO90,  ///< "keine 90"
    NO60,  ///< "keine 60"
    NO30,  ///< "keine 30"
    NO_TRICK ///< "schwarz": the other party takes no trick
};

/** One trick: the cards in the order they were played. */
struct TrickT
{
    int                            m_leader = 0;  ///< the player who led
    std::array<Card, PlayerCount> m_cards  = {}; ///< the cards, m_cards[ i ] played by player ( m_leader + i ) % 4
    int                            m_played = 0;  ///< how many cards lie on the table, 0 to 4
    int                            m_winner = -1; ///< the player who took it, -1 while it runs

    /** @brief The player who played a card of the trick.
     *  @param[in] position 0 for the lead, up to 3
     *  @return the player 0 to 3
     */
    int playerAt( int position ) const { return ( m_leader + position ) % PlayerCount; }

    /** @brief The points in the trick so far.
     *  @return their sum
     */
    int points() const
    {
        int sum = 0;
        for ( int i = 0; i < m_played; ++i )
            sum += doko::points( m_cards[ i ] );
        return sum;
    }
};

/** One line of the scoring sheet (TSR 7.2), credited to one party. */
struct ScoreLineT
{
    std::string m_what;   ///< what it is for, a key such as "won", "under90", "re", "fox"
    PartyE      m_party;  ///< the party that gets it
    int         m_points; ///< the game points
};

/** The result of a finished game. */
struct ScoreT
{
    std::array<int, 2>                 m_points       = {};     ///< the Augen of Re and Kontra
    std::array<int, 2>                 m_tricks       = {};     ///< the tricks of Re and Kontra
    std::optional<PartyE>              m_winner;                ///< who won; nothing when both missed their aim (TSR 7.1.3)
    std::vector<ScoreLineT>            m_lines;                 ///< every point and whom it goes to
    int                                m_value        = 0;      ///< the game's value seen from Re: Re's lines minus Kontra's
    bool                               m_solo         = false;  ///< scored as a solo (TSR 7.2.4)
    std::array<int, PlayerCount>       m_playerScores = {};     ///< what each player writes down
};

/** One announcement as it was made. */
struct CallEventT
{
    int    m_player;      ///< who said it
    PartyE m_party;       ///< for which party
    CallE  m_level;       ///< the highest level said at once
    int    m_trick;       ///< the trick running when it was said (0 = the first)
    int    m_cardsInHand; ///< the cards the player held then
};

/** @brief Who has won and the game points from the Augen, the tricks and the announcements (TSR 7.1, 7.2.2).
 *
 *  Special points and the players' scores are added by Game::score().
 *
 *  @param[in] points the Augen of Re and Kontra
 *  @param[in] tricks the tricks of Re and Kontra
 *  @param[in] reCall Re's highest announcement
 *  @param[in] kontraCall Kontra's highest announcement
 *  @return the result without special points
 */
ScoreT judge( const std::array<int, 2> &points, const std::array<int, 2> &tricks, CallE reCall, CallE kontraCall );

/** @brief Deals the cards at random.
 *  @param[in] rules the settings (the nines)
 *  @param[in,out] rng the random numbers
 *  @return the four hands, each sorted by kindOf()
 */
std::array<std::vector<Card>, PlayerCount> dealHands( const RulesT &rules, Rng &rng );

/** One game, from the first lead to the scoring. */
class Game
{
public:
    /** @brief A normal game; a hand with both Kreuz-Damen makes it a wedding (TSR 2.4.4, 4.4).
     *  @param[in] rules the settings
     *  @param[in] hands the four hands
     *  @param[in] leader the player who leads to the first trick
     *  @param[in] silentWedding a hand with both Kreuz-Damen plays a stille Hochzeit instead of announcing one
     */
    Game( const RulesT &rules, const std::array<std::vector<Card>, PlayerCount> &hands, int leader,
          bool silentWedding = false );

    /** @brief A solo (TSR 2.4.7).
     *  @param[in] rules the settings
     *  @param[in] hands the four hands
     *  @param[in] leader the player who leads to the first trick
     *  @param[in] soloist who plays alone
     *  @param[in] type the kind of solo
     *  @return the game
     */
    static Game solo( const RulesT &rules, const std::array<std::vector<Card>, PlayerCount> &hands, int leader,
                      int soloist, GameTypeE type );

    /** @brief An Armut (house rule): the two who exchanged cards are Re, against the two others; the special points
     *         count as in a normal game.
     *  @param[in] rules the settings
     *  @param[in] hands the four hands after the exchange
     *  @param[in] leader the player who leads to the first trick
     *  @param[in] poverty who gave what to whom
     *  @return the game
     */
    static Game armut( const RulesT &rules, const std::array<std::vector<Card>, PlayerCount> &hands, int leader,
                       const PovertyT &poverty );

    /** @brief The same game before its first card: the hands as dealt, the kind of game as it was declared.
     *  @return the game at its start, without announcements
     */
    Game fromStart() const;

    /** @brief The settings.
     *  @return them
     */
    const RulesT &rules() const { return m_rules; }

    /** @brief The exchange of an Armut.
     *  @return it; m_poor is -1 in every other game
     */
    const PovertyT &poverty() const { return m_poverty; }

    /** @brief The trumps of the game.
     *  @return the kind of game
     */
    GameTypeE type() const { return m_type; }

    /** @brief How the game came about; a wedding the bride wins alone turns into SOLO here.
     *  @return the contract
     */
    ContractE contract() const { return m_contract; }

    /** @brief The player with both Kreuz-Damen, the soloist, or in an Armut the one who took the trumps.
     *  @return the player, or -1 in a normal game
     */
    int declarer() const { return m_declarer; }

    /** @brief A player's party as it really is (for a wedding Kontra until the partner is found).
     *  @param[in] player 0 to 3
     *  @return the party
     */
    PartyE partyOf( int player ) const { return m_re[ player ] ? PartyE::RE : PartyE::KONTRA; }

    /** @brief Whether the wedding has found its partner or turned into a solo.
     *  @return true when it is settled or the game is no wedding
     */
    bool weddingSettled() const { return m_weddingTrick >= 0 || m_contract != ContractE::WEDDING; }

    /** @brief The player with both Karo-Asse when the house rule Schweine is on.
     *  @return the player, or -1
     */
    int swinesSeat() const { return m_swinesSeat; }

    /** @brief Whether the Schweine are in force (announced, or the first one played).
     *  @return true when they are the highest trumps now
     */
    bool swinesLive() const { return m_rules.m_swinesLive; }

    /** @brief The player with both Karo-Könige when the house rule Hyperschweine is on.
     *  @return the player, or -1
     */
    int hyperSeat() const { return m_hyperSeat; }

    /** @brief Whether the Hyperschweine are in force: the Schweine are, and their holder has shown one since.
     *  @return true when the Karo-Könige are the highest trumps now
     */
    bool hyperLive() const { return m_rules.m_hyperLive; }

    /** @brief The cards a player still holds.
     *  @param[in] player 0 to 3
     *  @return the hand
     */
    const std::vector<Card> &hand( int player ) const { return m_hands[ player ]; }

    /** @brief The hand a player was dealt.
     *  @param[in] player 0 to 3
     *  @return the hand
     */
    const std::vector<Card> &dealt( int player ) const { return m_dealt[ player ]; }

    /** @brief The finished tricks.
     *  @return them, the first first
     */
    const std::vector<TrickT> &tricks() const { return m_tricks; }

    /** @brief The trick on the table.
     *  @return it (m_played 0 between tricks)
     */
    const TrickT &current() const { return m_current; }

    /** @brief The number of the running trick, 0 for the first.
     *  @return the finished tricks
     */
    int trickIndex() const { return static_cast<int>( m_tricks.size() ); }

    /** @brief Whether all cards are played.
     *  @return true at the end
     */
    bool isOver() const { return trickIndex() == m_rules.trickCount(); }

    /** @brief The player whose turn it is.
     *  @return 0 to 3
     */
    int toPlay() const { return m_current.playerAt( m_current.m_played ); }

    /** @brief The cards the player to play may play.
     *  @return them
     */
    std::vector<Card> legal() const;

    /** @brief Plays a card for the player whose turn it is; a full trick is taken in at once.
     *  @param[in] card the card
     *  @return false when the card is not allowed (nothing changes then)
     */
    bool play( Card card );

    /** @brief The announcement a party has made.
     *  @param[in] party the party
     *  @return the highest level said
     */
    CallE calls( PartyE party ) const { return m_calls[ static_cast<int>( party ) ]; }

    /** @brief Every announcement in the order made.
     *  @return them
     */
    const std::vector<CallEventT> &callEvents() const { return m_callEvents; }

    /** @brief Whether a player may now announce up to a level for his party (TSR 6.2 to 6.4).
     *  @param[in] player 0 to 3
     *  @param[in] level the level to reach; the levels below it are said with it
     *  @return true when every level from the party's last one up to this one is still in time
     */
    bool mayCall( int player, CallE level ) const;

    /** @brief Announces up to a level.
     *  @param[in] player 0 to 3
     *  @param[in] level the level
     *  @return false when it is not allowed (nothing changes then)
     */
    bool call( int player, CallE level );

    /** @brief The points a party has taken in the finished tricks.
     *  @param[in] party the party
     *  @return the Augen
     */
    int pointsOf( PartyE party ) const;

    /** @brief The scoring; only meaningful when isOver().
     *  @return the result
     */
    ScoreT score() const;

private:
    /** @brief Finishes the full trick on the table: winner, wedding, next lead. */
    void closeTrick();

    /** @brief The cards a player must at least hold to say a level (TSR 6.2.2, 6.3.4, 6.4.2), without replies.
     *  @param[in] level the level
     *  @return the number of cards
     */
    int cardsNeeded( CallE level ) const;

    RulesT                                      m_rules;               ///< the settings
    GameTypeE                                   m_type     = GameTypeE::NORMAL; ///< the trumps
    ContractE                                   m_contract = ContractE::NORMAL; ///< how the game came about
    int                                         m_declarer = -1;       ///< wedding player, soloist or taker of an Armut
    int                                         m_weddingTrick = -1;   ///< the trick that settled the wedding
    std::array<bool, PlayerCount>               m_re       = {};       ///< who is Re
    std::array<std::vector<Card>, PlayerCount>  m_hands;               ///< the cards still held
    std::array<std::vector<Card>, PlayerCount>  m_dealt;               ///< the cards dealt
    std::vector<TrickT>                         m_tricks;              ///< the finished tricks
    TrickT                                      m_current;             ///< the trick on the table
    std::array<CallE, 2>                        m_calls    = {};       ///< the announcements of Re and Kontra
    std::array<bool, 2>                         m_partyOnTime = {};    ///< the party's Re or Kontra came in time as a first announcement
    int                                         m_swinesSeat  = -1;    ///< the holder of both Karo-Asse (house rule Schweine)
    int                                         m_hyperSeat   = -1;    ///< the holder of both Karo-Könige (Hyperschweine)
    PovertyT                                    m_poverty;             ///< the exchange of an Armut
    std::vector<CallEventT>                     m_callEvents;          ///< the announcements as made
};

/** @brief A short German word for an announcement level, for logs ("Re", "keine 90" ...).
 *  @param[in] level the level
 *  @param[in] party whose (PARTY reads Re or Kontra)
 *  @return the word
 */
std::string callName( CallE level, PartyE party );

} // namespace doko
