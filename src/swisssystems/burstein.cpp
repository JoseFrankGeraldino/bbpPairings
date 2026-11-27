#include <algorithm>
#include <deque>
#include <iterator>
#include <limits>
#include <list>
#include <ostream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include <matching/computer.h>
#include <tournament/tournament.h>
#include <utility/typesizes.h>
#include <utility/uintstringconversion.h>
#include <utility/uinttypes.h>

#include "burstein.h"
#include "common.h"
#include "dutch.h"

#ifndef OMIT_BURSTEIN
namespace swisssystems
{
  namespace burstein
  {
    namespace
    {
      using namespace detail;

      constexpr unsigned int adjustedScoreSize =
        utility::typesizes
            ::bitsToRepresent<unsigned int>(tournament::maxRounds - 1u)
          + utility::typesizes::bitsToRepresent<unsigned int>(
              tournament::maxPoints);
      static_assert(
        adjustedScoreSize >=
          utility::typesizes
            ::bitsToRepresent<unsigned int>(tournament::maxPoints),
        "Overflow");

      constexpr unsigned int pointsProductSize = adjustedScoreSize * 2u;
      static_assert(pointsProductSize / 2u >= adjustedScoreSize, "Overflow");

      /**
       * A type big enough to hold a player's score as seen by the opponents
       * (C.04.4.2 1.7.2).
       */
      typedef utility::uinttypes::uint_least<adjustedScoreSize> adjusted_score;
      /**
       * A type big enough to hold the Buchholz and Sonneborn-Berger sums.
       */
      typedef utility::uinttypes::uint_least<pointsProductSize> points_product;

      /**
       * @throws tournament::BuildLimitExceededException always.
       */
      [[noreturn]] void throwLimitExceeded(
        const tournament::Tournament &tournament)
      {
        throw tournament::BuildLimitExceededException(
          "This build supports at most "
            + (tournament.playedRounds > tournament::maxRounds
                ? utility::uintstringconversion::toString(tournament::maxRounds)
                    + " rounds."
                : utility::uintstringconversion
                      ::toString(tournament::maxPoints, 1)
                    + " points per match."));
      }

      /**
       * Return the current score of the player as seen by the opponents
       * (C.04.4.2 1.7): the points of the played rounds, without virtual
       * points from an acceleration, where each zero-point bye of the series
       * of zero-point byes that reaches the current round counts as a draw.
       *
       * @throws tournament::BuildLimitExceededException if the score does not
       * fit into the build's types.
       */
      adjusted_score getOpponentScore(
        const tournament::Player &player,
        const tournament::Tournament &tournament)
      {
        if (!player.isValid)
        {
          return 0;
        }
        adjusted_score result{ };
        tournament::round_index roundIndex{ };
        tournament::round_index byeSeries{ };
        for (const tournament::Match &match : player.matches)
        {
          if (roundIndex++ >= tournament.playedRounds)
          {
            break;
          }
          const tournament::points points = tournament.getPoints(player, match);
          result += points;
          if (result < points)
          {
            throwLimitExceeded(tournament);
          }
          if (
            !match.gameWasPlayed
              && !match.participatedInPairing
              && match.matchScore == tournament::MATCH_SCORE_LOSS)
          {
            ++byeSeries;
          }
          else
          {
            byeSeries = 0;
          }
        }
        if (tournament.pointsForDraw > tournament.pointsForZeroPointBye)
        {
          const adjusted_score bonus =
            adjusted_score(tournament.pointsForDraw)
              - tournament.pointsForZeroPointBye;
          for (tournament::round_index index{ }; index < byeSeries; ++index)
          {
            result += bonus;
            if (result < bonus)
            {
              throwLimitExceeded(tournament);
            }
          }
        }
        return result;
      }

      /**
       * Return the Sonneborn-Berger and the Buchholz sums of the player. A
       * round the player did not play counts as a round played against
       * himself with the registered result (C.04.4.2 1.7.2).
       *
       * @throws tournament::BuildLimitExceededException if a sum does not fit
       * into the build's types.
       */
      std::pair<points_product, points_product> calculateIndexSums(
        const tournament::Player &player,
        const tournament::Tournament &tournament,
        const std::vector<adjusted_score> &opponentScores)
      {
        points_product sonnebornBerger{ };
        points_product buchholz{ };
        if (!player.isValid)
        {
          return { sonnebornBerger, buchholz };
        }
        tournament::round_index roundIndex{ };
        for (const tournament::Match &match : player.matches)
        {
          if (roundIndex++ >= tournament.playedRounds)
          {
            break;
          }
          const points_product opponentScore{
            opponentScores[match.gameWasPlayed ? match.opponent : player.id]
          };
          const tournament::points points = tournament.getPoints(player, match);
          const points_product addend = opponentScore * points;
          sonnebornBerger += addend;
          buchholz += opponentScore;
          if (
            sonnebornBerger < addend
              || buchholz < opponentScore
              || (opponentScore && addend / opponentScore < points))
          {
            throwLimitExceeded(tournament);
          }
        }
        return { sonnebornBerger, buchholz };
      }

      /**
       * A class holding a player's Index (C.04.4.2 1.8.1): the Buchholz and the
       * Sonneborn-Berger values, followed by the pairing number. The players'
       * scores are not part of the ranking.
       */
      struct MetricScores
      {
        const points_product buchholz;
        const points_product sonnebornBerger;
        const tournament::player_index rankIndex;

        MetricScores(
            const std::pair<points_product, points_product> sums,
            const tournament::Player &player)
          : buchholz(sums.second),
            sonnebornBerger(sums.first),
            rankIndex(player.rankIndex)
        { }

        /**
         * Compare two players: the one that is less than the other has the
         * lower rank (smaller Buchholz, then smaller Sonneborn-Berger, then
         * larger pairing number).
         */
        bool operator<(const MetricScores &that) const
        {
          return
            std::tie(buchholz, sonnebornBerger, that.rankIndex)
              < std::tie(that.buchholz, that.sonnebornBerger, rankIndex);
        }
      };

      /**
       * Compute the weight of the edge to be passed to the matching algorithm.
       * useDueColor should be false for players with different scores.
       * The function assumes the two players are eligible to be paired (that
       * is, they are in the same scoregroup, or one could be floated into the
       * scoregroup of the other). The ranking of the player's opponents is not
       * incorporated.
       *
       * The edge weight is of the form 1 001 001 037 where the first 1
       * indicates two players are compatible (have not met and do not violate
       * absolute color preferences), the second one indicates the players are
       * from the same scoregroup (after merging), the third one indicates that
       * the players have different due colors, and the last section is reserved
       * for use in ranking the player's opponents.
       */
      matching_computer::edge_weight computeEdgeWeight(
        const tournament::Player &player0,
        const tournament::Player &player1,
        const std::vector<std::unordered_set<tournament::player_index>>
          &forbiddenPairs,
        bool sameScoreGroup,
        bool useDueColor)
      {
        return
          forbiddenPairs[player0.id].count(player1.id)
              || (player0.absoluteColorPreference()
                    && player1.absoluteColorPreference()
                    && player0.colorPreference == player1.colorPreference)
            ? 0
            : compatibleMultiplier
                + sameScoreGroup * sameScoreGroupMultiplier
                + (
                    sameScoreGroup
                      && useDueColor
                      && colorPreferencesAreCompatible(
                          player0.colorPreference,
                          player1.colorPreference)
                  ) * colorMultiplier;
      }

      /**
       * Check, for all scoregroups in the tentative matching, that all players
       * are matched (except one in the lowest matched scoregroup) and that
       * there is at most one floater from each scoregroup.
       */
      bool checkMatchingIsValid(
        const matching_computer &matchingComputer,
        const std::deque<tournament::player_index> &scoreGroups)
      {
        const std::vector<matching_computer::vertex_index> currentMatching =
          matchingComputer.getMatching();
        std::deque<tournament::player_index>::const_iterator
            scoreGroupIterator =
          scoreGroups.begin();

        assert(0 == *scoreGroupIterator);

        utility::uinttypes::uint_least_for_value<3> unmatchedPlayerCount{ };
        tournament::player_index scoreGroupBegin;
        tournament::player_index vertexIndex{ };
        for (const tournament::player_index matchedIndex : currentMatching)
        {
          if (vertexIndex >= scoreGroups.back())
          {
            return true;
          }
          if (vertexIndex >= *scoreGroupIterator)
          {
            unmatchedPlayerCount = 0;
            scoreGroupBegin = vertexIndex;
            do
            {
              ++scoreGroupIterator;
            } while (vertexIndex >= *scoreGroupIterator);
          }
          if (
            vertexIndex == matchedIndex && vertexIndex < *++scoreGroups.rbegin()
          )
          {
            return false;
          }
          if (
            vertexIndex == matchedIndex
              || matchedIndex < scoreGroupBegin
              || matchedIndex >= *scoreGroupIterator)
          {
            if (++unmatchedPlayerCount > (*scoreGroupIterator & 1 ? 2 : 1))
            {
              return false;
            }
          }
          ++vertexIndex;
        }
        return true;
      }

      /**
       * Check whether all the players except the excluded one can be paired
       * without violating the absolute criteria (C.04.4.2 2.1 C1 and C3), that
       * is, whether the player can receive the pairing-allocated bye.
       *
       * @throws std::length_error if there are too many players.
       */
      bool canPairAllExcept(
        const std::vector<const tournament::Player *> &players,
        const tournament::Player &excluded,
        const std::vector<std::unordered_set<tournament::player_index>>
          &forbiddenPairs)
      {
        std::vector<const tournament::Player *> others;
        for (const tournament::Player *const player : players)
        {
          if (player != &excluded)
          {
            others.push_back(player);
          }
        }
        if (others.size() > ~matching_computer::size_type{ })
        {
          throw std::length_error("");
        }
        matching_computer computer(others.size(), maxEdgeWeight);
        for (tournament::player_index index{ }; index < others.size(); ++index)
        {
          computer.addVertex();
        }
        for (tournament::player_index index0{ }; index0 < others.size(); ++index0)
        {
          for (
            tournament::player_index index1{ };
            index1 < index0;
            ++index1)
          {
            if (
              computeEdgeWeight(
                *others[index0],
                *others[index1],
                forbiddenPairs,
                true,
                false))
            {
              computer.setEdgeWeight(index0, index1, 1);
            }
          }
        }
        computer.computeMatching();
        const std::vector<matching_computer::vertex_index> matching =
          computer.getMatching();
        for (tournament::player_index index{ }; index < others.size(); ++index)
        {
          if (matching[index] == index)
          {
            return false;
          }
        }
        return true;
      }

      /**
       * A function to compute the color given to the first argument, whose
       * opponent is the second argument.
       */
      tournament::Color choosePlayerColor(
        const tournament::Player &player,
        const tournament::Player &opponent,
        const tournament::Tournament &tournament,
        const std::vector<MetricScores> &metricScores)
      {
        const tournament::Color result =
          choosePlayerNeutralColor(player, opponent);
        return
          result == tournament::COLOR_NONE
            ? player.colorPreference == tournament::COLOR_NONE
                ? player.rankIndex < opponent.rankIndex
                    ? player.rankIndex & 1u
                        ? invert(tournament.initialColor)
                        : tournament.initialColor
                    : opponent.rankIndex & 1u
                        ? tournament.initialColor
                        : invert(tournament.initialColor)
                : metricScores[player.id] < metricScores[opponent.id]
                    ? invert(opponent.colorPreference)
                    : player.colorPreference
            : result;
      }

      void printChecklist(
        const tournament::Tournament &tournament,
        const std::vector<const tournament::Player *> &sortedPlayers,
        std::ostream &ostream,
        std::vector<MetricScores> &metricScores,
        const tournament::Player *const bye = nullptr,
        const std::vector<const tournament::Player *> *const matching = nullptr)
      {
        swisssystems::printChecklist(
          ostream,
          std::deque<std::string>{
            "Buchholz",
            "Sonneborn-Berger",
            "Cur"
          },
          [&metricScores, &matching, bye, &tournament]
            (const tournament::Player &player)
          {
            const MetricScores &metricScore = metricScores[player.id];
            const tournament::Player *opponent =
              matching ? (*matching)[player.id] : nullptr;
            return std::deque<std::string>{
              utility::uintstringconversion
                ::toString(metricScore.buchholz, 1),
              utility::uintstringconversion
                ::toString(metricScore.sonnebornBerger, 2),
              bye == &player ? "(bye)"
                : opponent
                  ? '('
                      + utility::uintstringconversion
                          ::toString(opponent->id + 1u)
                      + (choosePlayerColor(
                            player,
                            *opponent,
                            tournament,
                            metricScores
                          ) == tournament::COLOR_WHITE ? 'W' : 'B'
                        )
                      + ')'
                : ""
            };
          },
          tournament,
          sortedPlayers
        );
      }
    }

    /**
     * Return a list of the pairings (in arbitrary order) produced by running
     * the Burstein algorithm. This runs in theoretical time O(n^3 + nr) for n
     * players and r previous rounds. If ostream is nonnull, output a checklist
     * file.
     *
     * @throws NoValidPairingExists if no valid pairing exists.
     */
    std::list<Pairing> computeMatching(
      tournament::Tournament &&tournament,
      std::ostream *const ostream)
    {
      // C.04.4.2 1.6: the seeding rounds, that is, half the rounds of the
      // tournament (rounded down) but at most 4, are paired with the Dutch
      // system.
      if (
        tournament.playedRounds
          < std::min<tournament::round_index>(tournament.expectedRounds / 2u, 4u)
      )
      {
#ifndef OMIT_DUTCH
        return dutch::computeMatching(std::move(tournament), ostream);
#else
        throw tournament::BuildLimitExceededException(
          "This build does not support the seeding rounds of the Burstein "
          "system, which are paired with the Dutch system.");
#endif
      }

      // Compute tiebreak scores for each player, and sort them into scoregroups
      // and within scoregroups.
      std::vector<const tournament::Player *> sortedPlayers;
      std::vector<adjusted_score> adjustedScores;
      // We add forbidden pairs due to previous pairings below
      auto forbiddenPairs = tournament.resolveForbiddenPairs(tournament.playedRounds);
      for (tournament::Player &player : tournament.players)
      {
        if (player.isValid)
        {
          if (player.matches.size() <= tournament.playedRounds)
          {
            sortedPlayers.push_back(&player);
          }
          for (const tournament::Match &match : player.matches)
          {
            if (match.gameWasPlayed)
            {
              forbiddenPairs[player.id].insert(match.opponent);
            }
          }
        }
        adjustedScores.push_back(getOpponentScore(player, tournament));
      }

      if (
        sortedPlayers.size() - (sortedPlayers.size() & 1u)
          > tournament::maxPlayers)
      {
        throw tournament::BuildLimitExceededException(
          "This build supports at most "
            + utility::uintstringconversion::toString(tournament::maxPlayers)
            + " players.");
      }

      std::vector<MetricScores> metricScores;
      for (const tournament::Player &player : tournament.players)
      {
        metricScores.emplace_back(
          calculateIndexSums(player, tournament, adjustedScores),
          player);
      }
      std::sort(
        sortedPlayers.begin(),
        sortedPlayers.end(),
        [&metricScores,&tournament](
          const tournament::Player *const player0,
          const tournament::Player *const player1)
        {
          return
            std::make_tuple(
              player1->scoreWithAcceleration(tournament),
              metricScores[player1->id]
            ) < std::make_tuple(
                  player0->scoreWithAcceleration(tournament),
                  metricScores[player0->id]);
        }
      );

      std::list<Pairing> result;

      // Choose the player to receive the bye, and add the bye to result. Do not
      // include the bye player in the vector of vertices.
      // The position of the bye player in sortedPlayers. An iterator would be
      // invalidated by the erase below.
      std::vector<const tournament::Player *>::difference_type byePosition{ };
      const tournament::Player *bye{ };
      if (sortedPlayers.size() & 1u)
      {
        // C.04.4.2 3.1: the player who has not received a bye or scored a
        // forfeit win, whose removal lets all the other players be paired,
        // with the lowest score, then the most played games, then the lowest
        // rank. The candidates are visited in that order.
        std::vector<const tournament::Player *> candidates(
          sortedPlayers.rbegin(),
          sortedPlayers.rend());
        std::stable_sort(
          candidates.begin(),
          candidates.end(),
          [&tournament](
            const tournament::Player *const player0,
            const tournament::Player *const player1)
          {
            const tournament::points score0 =
              player0->scoreWithAcceleration(tournament);
            const tournament::points score1 =
              player1->scoreWithAcceleration(tournament);
            return
              score0 != score1
                ? score0 < score1
                : player0->playedGames > player1->playedGames;
          });
        bool eligibleForBye{ };
        bool pairingIsPossible{ };
        auto playerIterator = sortedPlayers.end();
        for (const tournament::Player *const candidate : candidates)
        {
          if (!swisssystems::eligibleForBye(*candidate, tournament))
          {
            continue;
          }
          eligibleForBye = true;
          if (canPairAllExcept(sortedPlayers, *candidate, forbiddenPairs))
          {
            pairingIsPossible = true;
            playerIterator =
              std::find(sortedPlayers.begin(), sortedPlayers.end(), candidate);
            break;
          }
        }
        if (!eligibleForBye)
        {
          if (ostream)
          {
            printChecklist(
              tournament,
              sortedPlayers,
              *ostream,
              metricScores);
          }
          throw NoValidPairingException(
            "No player is eligible for the pairing-allocated bye.");
        }
        if (!pairingIsPossible)
        {
          if (ostream)
          {
            printChecklist(
              tournament,
              sortedPlayers,
              *ostream,
              metricScores);
          }
          throw NoValidPairingException(
            "The non-bye players cannot be simultaneously paired without "
            "violating the absolute criteria.");
        }
        result.emplace_back((*playerIterator)->id, (*playerIterator)->id);
        bye = *playerIterator;
        byePosition = playerIterator - sortedPlayers.begin();
        sortedPlayers.erase(playerIterator);
      }
      /**
       * The vector of players to be paired (not including the player receiving
       * the bye).
       */
      std::vector<const tournament::Player *> vertexLabels(
        sortedPlayers.begin(),
        sortedPlayers.end());

      if (bye)
      {
        sortedPlayers.insert(sortedPlayers.begin() + byePosition, bye);
      }

      matching_computer matchingComputer(vertexLabels.size(), maxEdgeWeight);
      if (vertexLabels.size() > ~matching_computer::size_type{ })
      {
        throw std::length_error("");
      }

      // Add the vertices to the matching computer.
      for (
        tournament::player_index playerIndex{ };
        playerIndex < vertexLabels.size();
        ++playerIndex)
      {
        matchingComputer.addVertex();
      }

      /**
       * The scoreGroups deque contains the vertex indices of the start of each
       * scoregroup in order. If a scoregroup can have no floaters to the next
       * scoregroup, the start index is included twice.
       */
      std::deque<tournament::player_index> scoreGroups{ 0, 0 };

      // Determine the scoregroups to be used for pairing, merging a scoregroup
      // and the one below it if the scoregroup cannot be paired.
      bool matchingIsValid = true;
      while (scoreGroups.back() < vertexLabels.size())
      {
        // Assign players to one scoregroup.
        scoreGroups.push_back(scoreGroups.back());
        do
        {
          // Keep merging with lower scoregroups as needed.
          const tournament::player_index scoreGroupBegin = scoreGroups.back();
          do
          {
            // Add all the players with one score to a scoregroup.
            for (
              tournament::player_index vertexIndex =
                *++++scoreGroups.rbegin();
              vertexIndex < scoreGroups.back();
              ++vertexIndex)
            {
              matchingComputer.setEdgeWeight(
                scoreGroups.back(),
                vertexIndex,
                computeEdgeWeight(
                  *vertexLabels[vertexIndex],
                  *vertexLabels[scoreGroups.back()],
                  forbiddenPairs,
                  vertexIndex >= *++scoreGroups.rbegin(),
                  false));
            }
            ++scoreGroups.back();
          } while (
            scoreGroups.back() < vertexLabels.size()
              && vertexLabels[scoreGroupBegin]
                    ->scoreWithAcceleration(tournament)
                  == vertexLabels[scoreGroups.back()]
                      ->scoreWithAcceleration(tournament)
          );
          // Create a virtual opponent for players in the current scoregroup
          // to ensure that no player in higher scoregroup remains unpaired.
          if (scoreGroups.back() & 1u)
          {
            for (
              tournament::player_index vertexIndex =
                *std::next(scoreGroups.rbegin(), 1);
              vertexIndex < scoreGroups.back();
              ++vertexIndex)
            {
              matchingComputer.setEdgeWeight(
                scoreGroups.back(),
                vertexIndex,
                compatibleMultiplier);
            }
          }
          matchingComputer.computeMatching();
          matchingIsValid = checkMatchingIsValid(matchingComputer, scoreGroups);
        } while (scoreGroups.back() < vertexLabels.size() && !matchingIsValid);
        if (
          scoreGroups.back() < vertexLabels.size() && !(scoreGroups.back() & 1u)
        )
        {
          scoreGroups.push_back(scoreGroups.back());
        }
      }

      // If the last scoregroup cannot be paired and there is another scoregroup
      // above it, merge the two scoregroups. Repeat.
      while (scoreGroups.size() > 3u && !matchingIsValid)
      {
        scoreGroups.pop_back();
        const tournament::player_index boundaryVertex = scoreGroups.back();
        scoreGroups.pop_back();
        const tournament::player_index scoreGroupBegin = scoreGroups.back();
        scoreGroups.pop_back();
        for (
          tournament::player_index outerIndex = scoreGroups.back();
          outerIndex < boundaryVertex;
          ++outerIndex)
        {
          for (
            tournament::player_index innerIndex = boundaryVertex;
            innerIndex < vertexLabels.size();
            ++innerIndex)
          {
            matchingComputer.setEdgeWeight(
              outerIndex,
              innerIndex,
              computeEdgeWeight(
                *vertexLabels[outerIndex],
                *vertexLabels[innerIndex],
                forbiddenPairs,
                outerIndex >= scoreGroupBegin,
                false));
          }
        }
        matchingComputer.computeMatching();
        scoreGroups.push_back(scoreGroupBegin);
        scoreGroups.push_back(vertexLabels.size());
        matchingIsValid = checkMatchingIsValid(matchingComputer, scoreGroups);
      }

      if (!matchingIsValid)
      {
        if (ostream)
        {
          printChecklist(
            tournament,
            sortedPlayers,
            *ostream,
            metricScores,
            bye);
        }
        throw NoValidPairingException(
          "The non-bye players cannot be simultaneously paired without "
          "violating the absolute criteria.");
      }

      // Optimize the matching so that players at the top of their scoregroup
      // play those at the bottom.

      std::vector<const tournament::Player *>
        matchingById(tournament.players.size());
      std::deque<tournament::player_index>::iterator scoreGroupIterator =
        scoreGroups.begin();
      tournament::player_index scoreGroupBegin = *scoreGroupIterator;
      tournament::player_index floaterIndex;
      bool isFloater{ };
      // Iterate over the scoregroups.
      while (++scoreGroupIterator != scoreGroups.end())
      {
        // Some scoregroup boundaries are repeated.
        if (scoreGroupBegin == *scoreGroupIterator)
        {
          continue;
        }
        // Collect the players to be paired in the scoregroup, including a
        // player floated from a higher scoregroup, ordered based on SB, etc.
        std::list<tournament::player_index> fullScoreGroup;
        for (
          tournament::player_index playerIndex = scoreGroupBegin;
          playerIndex < *scoreGroupIterator;
          ++playerIndex)
        {
          fullScoreGroup.push_back(playerIndex);
        }
        if (isFloater)
        {
          fullScoreGroup.push_back(floaterIndex);
          isFloater = false;
        }
        fullScoreGroup.sort(
          [&metricScores, &vertexLabels](const tournament::player_index index0,
             const tournament::player_index index1)
          {
            return
              metricScores[vertexLabels[index1]->id]
                < metricScores[vertexLabels[index0]->id];
          }
        );

        // Update edge weights to include the floater as part of the scoregroup,
        // as well as accounting for due color.
        for (const tournament::player_index vertexIndex : fullScoreGroup)
        {
          for (
            decltype(fullScoreGroup)::const_reverse_iterator neighborIterator =
              fullScoreGroup.rbegin();
            *neighborIterator != vertexIndex;
            ++neighborIterator)
          {
            matchingComputer.setEdgeWeight(
              vertexIndex,
              *neighborIterator,
              computeEdgeWeight(
                *vertexLabels[vertexIndex],
                *vertexLabels[*neighborIterator],
                forbiddenPairs,
                true,
                true));
          }
        }

        // Starting with the highest player, find the lowest player that
        // preserves the matching.
        for (
          decltype(fullScoreGroup)::const_iterator vertexIterator
            = fullScoreGroup.begin();
          vertexIterator != fullScoreGroup.end();
          ++vertexIterator)
        {
          if (!matchingById[vertexLabels[*vertexIterator]->id])
          {
            matching_computer::edge_weight neighborPriority = 1;
            for (
              decltype(fullScoreGroup)::const_iterator neighborIterator =
                std::next(vertexIterator, 1);
              neighborIterator != fullScoreGroup.end();
              ++neighborIterator)
            {
              if (!matchingById[vertexLabels[*neighborIterator]->id])
              {
                matching_computer::edge_weight edgeWeight =
                  computeEdgeWeight(
                    *vertexLabels[*vertexIterator],
                    *vertexLabels[*neighborIterator],
                    forbiddenPairs,
                    true,
                    true);
                if (edgeWeight)
                {
                  matchingComputer.setEdgeWeight(
                    *vertexIterator,
                    *neighborIterator,
                    edgeWeight + neighborPriority++);
                }
              }
            }
            matchingComputer.computeMatching();
            matching_computer::vertex_index match =
              matchingComputer.getMatching()[*vertexIterator];
            if (match >= *scoreGroupIterator)
            {
              floaterIndex = *vertexIterator;
              isFloater = true;
            }
            else
            {
              // Finalize the match so the two players will not be reassigned.
              matchingById[vertexLabels[*vertexIterator]->id] =
                vertexLabels[match];
              matchingById[vertexLabels[match]->id] =
                vertexLabels[*vertexIterator];
              result.emplace_back(
                vertexLabels[*vertexIterator]->id,
                vertexLabels[match]->id,
                choosePlayerColor(
                  *vertexLabels[*vertexIterator],
                  *vertexLabels[match],
                  tournament,
                  metricScores));

              finalizePair(*vertexIterator, match, matchingComputer);
            }
          }
        }

        scoreGroupBegin = *scoreGroupIterator;
      }

      if (ostream)
      {
        printChecklist(
          tournament,
          sortedPlayers,
          *ostream,
          metricScores,
          bye,
          &matchingById);
      }
      return result;
    }
  }
}
#endif
