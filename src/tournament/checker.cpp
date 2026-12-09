#include <iomanip>
#include <iostream>
#include <list>
#include <ostream>
#include <string>

#include <swisssystems/common.h>
#include <utility/uintstringconversion.h>

#include "checker.h"
#include "tournament.h"

#ifndef OMIT_CHECKER
namespace tournament
{
  namespace checker
  {
    namespace
    {
      /**
       * Format a pairing as "white - black" with 1-based pairing numbers, "0"
       * standing for a bye, as in the table of differences.
       */
      std::string pairingToString(const swisssystems::Pairing &pairing)
      {
        return utility::uintstringconversion::toString(pairing.white + 1u)
          + " - "
          + (pairing.black == pairing.white
              ? std::string("0")
              : utility::uintstringconversion::toString(pairing.black + 1u));
      }
    }

    /**
     * Check the pairings of the provided tournament, and write a report to
     * std::cout. Each round gets a "Result:" line saying consistent or
     * inconsistent, naming the first pairing that differs, and the report ends
     * with a summary line.
     *
     * @return true if every round of the tournament matches the pairings the
     *   checker computes.
     */
    bool check(
      const Tournament &originalTournament,
      const swisssystems::SwissSystem swissSystem,
      std::ostream *checklistStream,
      const std::string &filename)
    {
      const swisssystems::Info &info = swisssystems::getInfo(swissSystem);
      Tournament tournament = originalTournament;
      round_index consistentRounds{ };

      for (Player &player : tournament.players)
      {
        player.matches.clear();
        player.scoreWithoutAcceleration = 0;
      }

      // Iterate over the rounds.
      for (
        tournament.playedRounds = 0;
        tournament.playedRounds < originalTournament.playedRounds;
        ++tournament.playedRounds)
      {
        // Add byes.
        for (const player_index playerIndex : tournament.playersByRank)
        {
          Player &player = tournament.players[playerIndex];
          const Match &originalMatch =
            originalTournament.players
              [playerIndex]
              .matches
              [tournament.playedRounds];
          if (!originalMatch.participatedInPairing)
          {
            player.matches.push_back(originalMatch);
          }
        }

        tournament.updateRanks();
        tournament.computePlayerData();
        if (tournament.defaultAcceleration)
        {
          info.updateAccelerations(tournament, tournament.playedRounds);
        }


        std::cout << filename
          << ": Round #"
          << utility::uintstringconversion
              ::toString(tournament.playedRounds + 1u)
          << std::endl;
        if (checklistStream)
        {
          *checklistStream << "Round #"
            << utility::uintstringconversion
                 ::toString(tournament.playedRounds + 1u)
            << std::endl;
        }

        std::list<swisssystems::Pairing> correctMatching;
        bool roundConsistent{ true };

        try
        {
          correctMatching =
            info.computeMatching(
              Tournament(tournament),
              checklistStream);

          // Find the incorrect pairings.
          std::list<swisssystems::Pairing> providedMatching;
          for (
            decltype(correctMatching)::const_iterator iterator =
                correctMatching.begin(),
              nextIterator = iterator;
            iterator != correctMatching.end();
            iterator = nextIterator)
          {
            ++nextIterator;
            const Match &whiteMatch =
              originalTournament.players
                [iterator->white]
                .matches
                [tournament.playedRounds];

            if (
              whiteMatch.opponent == iterator->black
                && whiteMatch.color != tournament::COLOR_BLACK)
            {
              correctMatching.erase(iterator);
            }
            else
            {
              const Match &blackMatch =
                originalTournament.players
                  [iterator->black]
                  .matches
                  [tournament.playedRounds];

              if (iterator->white <= whiteMatch.opponent)
              {
                providedMatching.emplace_back(
                  iterator->white,
                  whiteMatch.opponent,
                  whiteMatch.color);
              }
              if (
                iterator->black != iterator->white
                  && iterator->black <= blackMatch.opponent)
              {
                providedMatching.emplace_back(
                  iterator->black,
                  blackMatch.opponent,
                  blackMatch.color);
              }
            }
          }

          // Output the incorrect pairings.
          if (!correctMatching.empty())
          {
            roundConsistent = false;
            swisssystems::sortResults(providedMatching, tournament);
            swisssystems::sortResults(correctMatching, tournament);

            // The first row of the table below is the first pairing, in board
            // order, on which the checker and the file disagree.
            std::cout << "  Result: INCONSISTENT. First difference: checker "
              << pairingToString(correctMatching.front())
              << ", tournament "
              << (providedMatching.empty()
                    ? std::string("none")
                    : pairingToString(providedMatching.front()))
              << std::endl;

            std::cout << "  Checker pairings"
              << std::setfill(' ')
              << std::setw(8)
              << ""
              << "Tournament pairings "
              << std::endl;

            std::list<swisssystems::Pairing>::const_iterator
                correctPairingsIterator =
              correctMatching.begin();
            for (
              const swisssystems::Pairing &providedPairing : providedMatching)
            {
              std::cout << "    " << std::right << std::setw(3);
              if (correctPairingsIterator == correctMatching.end())
              {
                std::cout << "" << "   " << std::setw(3) << "";
              }
              else
              {
                std::cout
                  << utility::uintstringconversion
                      ::toString(correctPairingsIterator->white + 1u)
                  << " - "
                  << std::setw(3)
                  << (correctPairingsIterator->black
                          == correctPairingsIterator->white
                        ? "0"
                        : utility::uintstringconversion
                            ::toString(correctPairingsIterator->black + 1u));
              }
              std::cout << std::setw(16)
                << ""
                << std::setw(3)
                << utility::uintstringconversion::toString(
                    providedPairing.white + 1u)
                << " - "
                << std::setw(3)
                << (providedPairing.black == providedPairing.white
                      ? "0"
                      : utility::uintstringconversion
                          ::toString(providedPairing.black + 1u))
                << std::endl;

              if (correctPairingsIterator != correctMatching.end())
              {
                ++correctPairingsIterator;
              }
            }
            std::cout << std::endl;
          }
        }
        catch (const swisssystems::NoValidPairingException &exception)
        {
          roundConsistent = false;
          std::cout << "  Result: INCONSISTENT. "
            << "No valid pairing exists for round "
            << utility::uintstringconversion
                ::toString(tournament.playedRounds + 1u)
            << '.'
            << std::endl
            << std::endl;
        }

        if (roundConsistent)
        {
          ++consistentRounds;
          std::cout << "  Result: consistent" << std::endl;
        }

        // Add the results of the round.
        for (const player_index playerIndex : tournament.playersByRank)
        {
          Player &player = tournament.players[playerIndex];
          const Match &match =
            originalTournament.players
              [playerIndex]
              .matches
              [tournament.playedRounds];
          if (match.participatedInPairing)
          {
            player.matches.push_back(match);
          }
          player.scoreWithoutAcceleration +=
            tournament.getPoints(player, match);
        }
      }

      const bool allConsistent =
        consistentRounds == originalTournament.playedRounds;
      std::cout << filename
        << ": "
        << (allConsistent ? "CONSISTENT" : "INCONSISTENT")
        << ", "
        << utility::uintstringconversion::toString(consistentRounds)
        << " of "
        << utility::uintstringconversion
            ::toString(originalTournament.playedRounds)
        << " rounds match the checker."
        << std::endl;
      return allConsistent;
    }
  }
}
#endif
