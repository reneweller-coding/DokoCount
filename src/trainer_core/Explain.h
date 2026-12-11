/** @file Explain.h
 *  @brief Why a card is the best: the principles of the lessons S1, S4, S5 and S6 (schmieren, sparen, Fuchs nicht
 *         hergeben, Fehl-Ass, Trumpf ziehen, frei machen ...), shared by the lessons and the tip in the free game.
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Game.h"
#include "doko_core/Strong.h"

#include <array>
#include <string>
#include <vector>

namespace trainer
{

/** Why the best card of the strong evaluation is the best, for the tip in the free game. */
struct ExplainT
{
    std::string m_key;            ///< the text key of the short line ("tip.why.s1.smear", "tip.why.none" ...)
    doko::Card  m_best;           ///< the best card
    doko::Card  m_next;           ///< the card the principle compares it with (the best card clearly worse)
    doko::Card  m_second;         ///< the second best card (m_lead is measured against it)
    int         m_percent = 0;    ///< the chance of an ace to go through, in percent (Fehl-Ass keys only)
    int         m_suit    = 0;    ///< the best card's suit, 0 to 3 (frei machen)
    double      m_lead    = -1.0; ///< game points the best card brings more than the second; negative: too small
};

/** @brief Explains the best card of an evaluation with the principle of the lessons that fits the moment: the soloist's
 *         opponents after S5, a lead after S4, a discard after S6, else adding to a trick after S1. Only what the
 *         player can know is used (the parties as far as they are shown).
 *  @param[in] game the game; the player is the one to play
 *  @param[in] seat the player
 *  @param[in] values the strong bot's evaluation of his cards (doko::evaluateCards), best first
 *  @return the explanation; "tip.why.none" when no principle fits, "tip.why.only" with one card to play,
 *          "tip.why.equal" when the cards hardly differ
 *  @pre seat is game.toPlay()
 */
ExplainT explainChoice( const doko::Game &game, int seat, const std::vector<doko::CardValueT> &values );

/** @brief Explains why the best card of an evaluation is better than the card the player played instead (the game
 *         review), with the same principles as explainChoice() and only from what the player could know then.
 *  @param[in] game the game just before the card; the player is the one to play
 *  @param[in] seat the player
 *  @param[in] values the strong bot's evaluation of his cards (doko::evaluateCards), best first
 *  @param[in] played the card he played, not the best one
 *  @return the explanation: m_next and m_second are the card played, m_lead what it cost in game points; the key
 *          is "tip.why.none" when no principle tells the two cards apart
 *  @pre seat is game.toPlay()
 */
ExplainT explainMistake( const doko::Game &game, int seat, const std::vector<doko::CardValueT> &values,
                         doko::Card played );

} // namespace trainer

namespace trainer::detail
{

using SidesT = std::array<int, doko::PlayerCount>; ///< per seat: 1 the player's party, 0 the other, -1 not known

/** @brief The parties as they really are, seen from the player to play (for the lessons, which show them).
 *  @param[in] game the game
 *  @return the sides
 */
SidesT trueSides( const doko::Game &game );

/** @brief The parties as far as the player to play can know them (doko::PartyView).
 *  @param[in] game the game
 *  @return the sides
 */
SidesT knownSides( const doko::Game &game );

/** @brief The different cards the player to play may play.
 *  @param[in] game the game
 *  @return each allowed card once
 */
std::vector<doko::Card> distinctLegal( const doko::Game &game );

/** @brief The groups each player has shown to be out of: he did not follow a lead of them (TSR 5.2.2).
 *  @param[in] game the game so far
 *  @return per seat a bit mask of the groups 0 to 4
 */
std::array<int, 4> shownVoids( const doko::Game &game );

/** @brief Who leads the running trick so far.
 *  @param[in] game the game, at least one card in the running trick
 *  @param[out] best the card that leads it
 *  @return the seat
 */
int trickLeader( const doko::Game &game, doko::Card &best );

/** @brief How often a group was led in the finished tricks.
 *  @param[in] game the game
 *  @param[in] group a suit 0 to 3 or TrumpGroup
 *  @return the number of tricks led with it
 */
int timesLed( const doko::Game &game, int group );

/** @brief The principle behind the best card added to a running trick (S1), as a text key; "why.s1.other" when none
 *         of the lesson's principles explains it.
 *  @param[in] game the moment; the player to play adds a card
 *  @param[in] sides the parties as the player knows them
 *  @param[in] best the best card
 *  @param[in] next the best of the clearly worse cards (the best itself when there is none)
 *  @return the key of the explanation
 */
std::string smearPrinciple( const doko::Game &game, const SidesT &sides, doko::Card best, doko::Card next );

/** @brief The principle behind the best lead (S4), as a text key; "why.s4.other" when none explains it.
 *  @param[in] game the moment; the player to play leads
 *  @param[in] sides the parties as the player knows them
 *  @param[in] best the best card
 *  @param[in] next the best of the clearly worse cards (the best itself when there is none)
 *  @return the key of the explanation
 */
std::string leadPrinciple( const doko::Game &game, const SidesT &sides, doko::Card best, doko::Card next );

/** @brief The principle behind the best discard (S6), as a text key; "why.s6.other" when none explains it (also
 *         when the best card is a trump: that is S1's stechen).
 *  @param[in] game the moment; the player to play cannot follow
 *  @param[in] sides the parties as the player knows them
 *  @param[in] best the best card
 *  @param[in] next the best of the clearly worse cards (the best itself when there is none)
 *  @return the key of the explanation
 */
std::string discardPrinciple( const doko::Game &game, const SidesT &sides, doko::Card best, doko::Card next );

/** @brief The principle behind the best card against a solo (S5), as a text key; "why.s5.other" when none explains
 *         it.
 *  @param[in] game the moment; the player to play is not the soloist
 *  @param[in] best the best card
 *  @param[in] next the best of the clearly worse cards (the best itself when there is none)
 *  @return the key of the explanation
 */
std::string soloPrinciple( const doko::Game &game, doko::Card best, doko::Card next );

} // namespace trainer::detail
