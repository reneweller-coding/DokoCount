/** @file Errors.h
 *  @brief What kind of mistake a wrong count probably is (PLAN 4, "Nachzählen").
 *
 *  The difference between the given and the right number points to the cause: a trick forgotten or counted for
 *  the wrong side, aces counted as tens, a slip at a ten, or a trick added up wrong.
 *
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Task.h"

#include <cstdint>
#include <string>

namespace trainer
{

/** The kinds of mistake. */
enum class ErrorE : std::uint8_t
{
    NONE,         ///< right
    MISSED_TRICK, ///< a counted trick left out
    WRONG_SIDE,   ///< a trick of the other side counted
    ACE_AS_TEN,   ///< each ace counted as ten
    CARRY,        ///< off by ten or twenty: a slip when passing a ten
    TRICK_VALUE,  ///< a trick added up wrong
    CARD_VALUE,   ///< a card's value not known
    WRONG_CHOICE  ///< a wrong choice (estimate, compare, who takes)
};

/** @brief A key for the kind of mistake (texts, logs, the progress file).
 *  @param[in] error the kind
 *  @return "missed_trick" ...
 */
std::string errorKey( ErrorE error );

/** @brief Sorts a wrong answer.
 *  @param[in] task the task
 *  @param[in] question the index of the question
 *  @param[in] given the answer given
 *  @return the probable kind of mistake; NONE when it is right
 */
ErrorE classify( const TaskT &task, int question, int given );

} // namespace trainer
