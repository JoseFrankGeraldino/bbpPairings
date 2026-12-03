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
       * Check whether the two players may meet: they have not met
       * (C.04.4.2 2.1.1, [C1]) and do not have the same absolute colour
       * preference (2.1.3, [C3]).
       */
      bool compatible(
        const tournament::Player &player0,
        const tournament::Player &player1,
        const std::vector<std::unordered_set<tournament::player_index>>
          &forbiddenPairs)
      {
        return
          !forbiddenPairs[player0.id].count(player1.id)
            && !forbiddenPairs[player1.id].count(player0.id)
            && !(player0.absoluteColorPreference()
                  && player1.absoluteColorPreference()
                  && player0.colorPreference == player1.colorPreference);
      }

      /**
       * The place of a player still to be paired while a bracket is paired.
       */
      enum Role : unsigned char
      {
        ROLE_BRACKET, // in the bracket (C.04.4.2 1.2.2)
        ROLE_NEXT, // resident of the next scoregroup
        ROLE_LOWER // in a lower scoregroup
      };

      /**
       * The position of a score among the scores of the players still to be
       * paired, 0 for the lowest score.
       */
      typedef tournament::player_index score_level;

      /**
       * Add one field per score level to the edge weight, from the highest
       * level down. Field j holds 1 when the edge makes an outgoing floater
       * whose score level is below j. The sum over a matching then counts, in
       * field j, the floaters with a score below level j: with the number of
       * floaters fixed, the matching maximises these counts from the highest
       * level down, that is, it minimises the scores of the floaters taken in
       * descending order (C.04.4.2 2.3.2, [C6]).
       */
      void insertFloaterScoreFields(
        matching_computer::edge_weight &edgeWeight,
        const bool floats,
        const score_level floaterLevel,
        const score_level levelCount,
        const unsigned int fieldBits)
      {
        for (score_level level = levelCount; level > 0u; --level)
        {
          edgeWeight <<= fieldBits;
          edgeWeight |= floats && floaterLevel < level - 1u;
        }
      }

      /**
       * Compute the weight of the edge between two players still to be
       * paired, while the bracket is paired. A maximum weight matching of all
       * the players still to be paired then satisfies, in this order of
       * priority (C.04.4.2 2.2 and 2.3; one field each, fieldBits wide):
       * - [C4] all the players are paired (absolute criteria: no edge);
       * - [C5] the number of pairs in the bracket is maximal;
       * - [C6] the scores of the outgoing floaters of the bracket, taken in
       *   descending order, are minimal (one field per score level);
       * - [C7] the next bracket (the outgoing floaters and the next
       *   scoregroup) complies with [C5] and [C6]: its number of pairs is
       *   maximal, then the scores of its outgoing floaters are minimal;
       * - [C8] the number of players of the bracket who do not get their
       *   colour preference is minimal: a pair of the bracket counts when
       *   both colour preferences can be granted (C.04.4.2 1.5).
       * The lowest field is left at zero for the order of pairings
       * (Article 4).
       */
      matching_computer::edge_weight computeEdgeWeight(
        const tournament::Player &player0,
        const Role role0,
        const score_level level0,
        const tournament::Player &player1,
        const Role role1,
        const score_level level1,
        const std::vector<std::unordered_set<tournament::player_index>>
          &forbiddenPairs,
        const score_level levelCount,
        const unsigned int fieldBits,
        const matching_computer::edge_weight &maxEdgeWeight)
      {
        matching_computer::edge_weight result{ maxEdgeWeight };
        result &= 0u;
        if (!compatible(player0, player1, forbiddenPairs))
        {
          return result;
        }

        // [C4]
        result |= 1u;

        // [C5]
        const bool bothInBracket =
          role0 == ROLE_BRACKET && role1 == ROLE_BRACKET;
        result <<= fieldBits;
        result |= bothInBracket;

        // [C6] A player of the bracket paired outside it floats.
        insertFloaterScoreFields(
          result,
          (role0 == ROLE_BRACKET) != (role1 == ROLE_BRACKET),
          role0 == ROLE_BRACKET ? level0 : level1,
          levelCount,
          fieldBits);

        // [C7] The next bracket pairs a resident of the next scoregroup with
        // another one or with a floater of the bracket. A player of the next
        // bracket paired with a player of a lower scoregroup floats from it.
        result <<= fieldBits;
        result |=
          (role0 == ROLE_NEXT && role1 != ROLE_LOWER)
            || (role1 == ROLE_NEXT && role0 != ROLE_LOWER);
        insertFloaterScoreFields(
          result,
          (role0 == ROLE_LOWER) != (role1 == ROLE_LOWER),
          role0 == ROLE_LOWER ? level1 : level0,
          levelCount,
          fieldBits);

        // [C8]
        result <<= fieldBits;
        result |=
          bothInBracket
            && colorPreferencesAreCompatible(
                player0.colorPreference,
                player1.colorPreference);

        // Article 4
        result <<= fieldBits;
        return result;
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
        const matching_computer::edge_weight one{ 1u };
        matching_computer computer(others.size(), one);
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
            if (compatible(*others[index0], *others[index1], forbiddenPairs))
            {
              computer.setEdgeWeight(index0, index1, one);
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

      /**
       * Pair the highest bracket (C.04.4.2 1.9.2): the incoming floaters and
       * the highest scoregroup not paired yet. remaining holds the players
       * still to be paired, by descending score, and isFloater marks the
       * incoming floaters. The pairs are added to result and matchingById,
       * the paired players are removed from remaining, and isFloater then
       * marks the outgoing floaters, which are the incoming floaters of the
       * next bracket.
       *
       * Return false if the players cannot all be paired ([C4]).
       *
       * @throws std::length_error if there are too many players.
       */
      bool pairBracket(
        std::vector<const tournament::Player *> &remaining,
        std::vector<bool> &isFloater,
        std::list<Pairing> &result,
        std::vector<const tournament::Player *> &matchingById,
        const tournament::Tournament &tournament,
        const std::vector<std::unordered_set<tournament::player_index>>
          &forbiddenPairs,
        const std::vector<MetricScores> &metricScores)
      {
        if (remaining.size() > ~matching_computer::size_type{ })
        {
          throw std::length_error("");
        }
        const tournament::player_index vertexCount = remaining.size();

        // The residents are the players of the highest scoregroup that has
        // not been paired yet; the incoming floaters have higher scores.
        std::vector<tournament::points> scores;
        for (const tournament::Player *const player : remaining)
        {
          scores.push_back(player->scoreWithAcceleration(tournament));
        }
        tournament::player_index firstResident{ };
        while (
          firstResident < vertexCount && isFloater[remaining[firstResident]->id]
        )
        {
          ++firstResident;
        }
        if (firstResident >= vertexCount)
        {
          return false;
        }
        const tournament::points residentScore = scores[firstResident];
        std::vector<Role> roles;
        bool nextScoreFound{ };
        tournament::points nextScore{ };
        for (tournament::player_index index{ }; index < vertexCount; ++index)
        {
          if (
            isFloater[remaining[index]->id] || scores[index] == residentScore)
          {
            roles.push_back(ROLE_BRACKET);
          }
          else
          {
            if (!nextScoreFound)
            {
              nextScoreFound = true;
              nextScore = scores[index];
            }
            roles.push_back(
              scores[index] == nextScore ? ROLE_NEXT : ROLE_LOWER);
          }
        }

        std::vector<tournament::points> distinctScores(scores);
        std::sort(distinctScores.begin(), distinctScores.end());
        distinctScores.erase(
          std::unique(distinctScores.begin(), distinctScores.end()),
          distinctScores.end());
        const score_level levelCount = distinctScores.size();
        std::vector<score_level> levels;
        for (const tournament::points score : scores)
        {
          levels.push_back(
            std::lower_bound(
                distinctScores.begin(),
                distinctScores.end(),
                score)
              - distinctScores.begin());
        }

        // The sum of a field over a matching is at most vertexCount / 2, and
        // the Article 4 field holds at most vertexCount.
        const unsigned int fieldBits =
          utility::typesizes::bitsToRepresent<unsigned int>(vertexCount);
        const unsigned int weightBits =
          fieldBits * (2u * static_cast<unsigned int>(levelCount) + 5u);
        // The matching computer needs two more bits than the edge weights.
        matching_computer::edge_weight maxEdgeWeight{ 1u };
        maxEdgeWeight.shiftGrow(weightBits + 2u);
        maxEdgeWeight >>= 2u;
        maxEdgeWeight -= 1u;
        matching_computer::edge_weight zero{ maxEdgeWeight };
        zero &= 0u;

        matching_computer computer(vertexCount, maxEdgeWeight);
        for (tournament::player_index index{ }; index < vertexCount; ++index)
        {
          computer.addVertex();
        }
        // baseWeights[index0][index1] for index1 < index0.
        std::vector<std::vector<matching_computer::edge_weight>> baseWeights(
          vertexCount);
        for (tournament::player_index index0{ }; index0 < vertexCount; ++index0)
        {
          for (
            tournament::player_index index1{ };
            index1 < index0;
            ++index1)
          {
            baseWeights[index0].push_back(
              computeEdgeWeight(
                *remaining[index0],
                roles[index0],
                levels[index0],
                *remaining[index1],
                roles[index1],
                levels[index1],
                forbiddenPairs,
                levelCount,
                fieldBits,
                maxEdgeWeight));
            computer.setEdgeWeight(
              index0,
              index1,
              baseWeights[index0].back());
          }
        }
        const auto baseWeight =
          [&baseWeights](
            const tournament::player_index index0,
            const tournament::player_index index1)
            -> const matching_computer::edge_weight &
          {
            return
              index0 > index1
                ? baseWeights[index0][index1]
                : baseWeights[index1][index0];
          };

        computer.computeMatching();
        {
          const std::vector<matching_computer::vertex_index> matching =
            computer.getMatching();
          for (tournament::player_index index{ }; index < vertexCount; ++index)
          {
            if (matching[index] == index)
            {
              return false;
            }
          }
        }

        // C.04.4.2 4.1: the players of the bracket by in-bracket sequence
        // number (BSN), that is, by ranking order (Article 1.8).
        std::vector<tournament::player_index> bracket;
        for (tournament::player_index index{ }; index < vertexCount; ++index)
        {
          if (roles[index] == ROLE_BRACKET)
          {
            bracket.push_back(index);
          }
        }
        std::sort(
          bracket.begin(),
          bracket.end(),
          [&metricScores, &remaining](
            const tournament::player_index index0,
            const tournament::player_index index1)
          {
            return
              metricScores[remaining[index1]->id]
                < metricScores[remaining[index0]->id];
          });
        std::vector<tournament::player_index> bsn(vertexCount);
        for (tournament::player_index index{ }; index < bracket.size(); ++index)
        {
          bsn[bracket[index]] = index + 1u;
        }

        // C.04.4.2 3.2.2 and 4.2 to 4.3: among the pairings that comply best
        // with the criteria, take the first one in the order of Article 4.
        // A pairing comes first if BSN 1 has the opponent with the larger BSN,
        // an outgoing floater (virtual opponent, BSN 0) coming last; then BSN
        // 2, and so on. So, for each player by BSN, add the BSN of each
        // possible opponent in the bracket to the Article 4 field of the edge
        // and keep the opponent of the best matching.
        std::vector<bool> decided(vertexCount);
        std::vector<bool> paired(vertexCount);
        for (const tournament::player_index vertex : bracket)
        {
          if (decided[vertex])
          {
            continue;
          }
          decided[vertex] = true;
          for (const tournament::player_index neighbor : bracket)
          {
            if (!decided[neighbor] && baseWeight(vertex, neighbor))
            {
              matching_computer::edge_weight edgeWeight =
                baseWeight(vertex, neighbor);
              edgeWeight += bsn[neighbor];
              computer.setEdgeWeight(vertex, neighbor, std::move(edgeWeight));
            }
          }
          computer.computeMatching();
          const tournament::player_index match =
            computer.getMatching()[vertex];
          if (roles[match] == ROLE_BRACKET)
          {
            decided[match] = true;
            paired[vertex] = true;
            paired[match] = true;
            const tournament::Player &player = *remaining[vertex];
            const tournament::Player &opponent = *remaining[match];
            matchingById[player.id] = &opponent;
            matchingById[opponent.id] = &player;
            result.emplace_back(
              player.id,
              opponent.id,
              choosePlayerColor(player, opponent, tournament, metricScores));
            // Keep the pair in the matching from now on.
            for (
              tournament::player_index index{ };
              index < vertexCount;
              ++index)
            {
              if (index != vertex && index != match)
              {
                computer.setEdgeWeight(vertex, index, zero);
                computer.setEdgeWeight(match, index, zero);
              }
            }
            computer.setEdgeWeight(vertex, match, baseWeight(vertex, match));
          }
          else
          {
            // The player floats: no opponent in the bracket any more.
            for (const tournament::player_index neighbor : bracket)
            {
              if (neighbor != vertex && !decided[neighbor])
              {
                computer.setEdgeWeight(vertex, neighbor, zero);
              }
            }
          }
        }

        std::vector<const tournament::Player *> unpaired;
        for (tournament::player_index index{ }; index < vertexCount; ++index)
        {
          isFloater[remaining[index]->id] =
            roles[index] == ROLE_BRACKET && !paired[index];
          if (!paired[index])
          {
            unpaired.push_back(remaining[index]);
          }
        }
        remaining = std::move(unpaired);
        return true;
      }
    }

    /**
     * Return a list of the pairings (in arbitrary order) produced by running
     * the Burstein algorithm. This runs in theoretical time O(s n^3 + nr) for n
     * players, s scoregroups and r previous rounds. If ostream is nonnull,
     * output a checklist file.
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

      // C.04.4.2 1.9.2: pair the brackets from the top scoregroup down.
      std::vector<const tournament::Player *>
        matchingById(tournament.players.size());
      std::vector<bool> isFloater(tournament.players.size());
      while (!vertexLabels.empty())
      {
        if (
          !pairBracket(
            vertexLabels,
            isFloater,
            result,
            matchingById,
            tournament,
            forbiddenPairs,
            metricScores))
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
