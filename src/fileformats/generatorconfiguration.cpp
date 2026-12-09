#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>

#include <tournament/generator.h>
#include <tournament/tournament.h>
#include <utility/uintstringconversion.h>

#include "generatorconfiguration.h"
#include "types.h"

#ifndef OMIT_GENERATOR
namespace fileformats
{
  namespace generatorconfiguration
  {
    /**
     * The longest list of tie-break descriptors a configuration may give.
     */
    constexpr std::string::size_type maxTieBreaksLength = 120u;

    /**
     * Read a configuration file and extract the parameters.
     *
     * @throws FileReaderException if the file could not be read.
     * @throws FileFormatException on malformed input.
     * @throws tournament::BuildLimitExceededException if parameters are not
     * supported by the constants in tournament.h.
     */
    void readFile(
      tournament::generator::Configuration &configuration,
      std::istream &inputStream)
    {
      while (inputStream.good())
      {
        std::string buffer;
        std::getline(inputStream, buffer);
        std::istringstream innerStream(buffer);
        while (innerStream.good())
        {
          std::string line;
          std::getline(innerStream, line, '\r');
          if (line.length() && line[0] != '#')
          {
            std::istringstream stringStream(line);
            std::string propertyName;
            std::getline(stringStream, propertyName, '=');
            std::string propertyValue;
            std::getline(stringStream, propertyValue);
            bool usePairingAllocatedByeValue{ };
            if (stringStream)
            {
              try
              {
                if (propertyName == "PlayersNumber")
                {
                  configuration.playersNumber =
                    utility::uintstringconversion
                      ::parse<tournament::player_index>(propertyValue);
                }
                else if (propertyName == "RoundsNumber")
                {
                  configuration.roundsNumber =
                    utility::uintstringconversion
                      ::parse<tournament::round_index>(propertyValue);
                  configuration.tournament.expectedRounds =
                    configuration.roundsNumber;
                }
                else if (propertyName == "DrawPercentage")
                {
                  configuration.drawPercentage =
                    utility::uintstringconversion::parse<
                      decltype(configuration.drawPercentage)
                    >(propertyValue);
                  if (configuration.drawPercentage > 100)
                  {
                    throw std::invalid_argument("");
                  }
                }
                else if (propertyName == "ForfeitRate")
                {
                  configuration.forfeitRate = std::stof(propertyValue);
                  if (configuration.forfeitRate < 1)
                  {
                    throw std::invalid_argument("");
                  }
                }
                else if (propertyName == "RetiredRate")
                {
                  configuration.retiredRate = std::stof(propertyValue);
                  if (configuration.retiredRate < 2)
                  {
                    throw std::invalid_argument("");
                  }
                }
                else if (
                  propertyName == "HalfPointByeRate"
                    || propertyName == "HalfPointByteRate")
                {
                  configuration.halfPointByeRate = std::stof(propertyValue);
                  if (configuration.halfPointByeRate < 1)
                  {
                    throw std::invalid_argument("");
                  }
                }
                else if (propertyName == "HighestRating")
                {
                  configuration.highestRating =
                    utility::uintstringconversion
                      ::parse<tournament::rating>(propertyValue);
                }
                else if (propertyName == "LowestRating")
                {
                  configuration.lowestRating =
                    utility::uintstringconversion
                      ::parse<tournament::rating>(propertyValue);
                }
                else if (propertyName == "PointsForWin")
                {
                  configuration.tournament.pointsForWin =
                    utility::uintstringconversion
                      ::parse<tournament::points>(propertyValue, 1);
                  if (!usePairingAllocatedByeValue)
                  {
                    configuration.tournament.pointsForPairingAllocatedBye =
                      configuration.tournament.pointsForWin;
                  }
                }
                else if (propertyName == "PointsForDraw")
                {
                  configuration.tournament.pointsForDraw =
                    utility::uintstringconversion
                      ::parse<tournament::points>(propertyValue, 1);
                }
                else if (propertyName == "PointsForLoss")
                {
                  configuration.tournament.pointsForLoss =
                    utility::uintstringconversion
                      ::parse<tournament::points>(propertyValue, 1);
                }
                else if (propertyName == "PointsForZPB")
                {
                  configuration.tournament.pointsForZeroPointBye =
                    utility::uintstringconversion
                      ::parse<tournament::points>(propertyValue, 1);
                }
                else if (propertyName == "PointsForForfeitLoss")
                {
                  const auto value =
                    utility::uintstringconversion
                      ::parse<tournament::points>(propertyValue, 1);
                  configuration.tournament.pointsForForfeitLoss = value;
                  configuration.tournament.pointsForZeroPointBye = value;
                }
                else if (propertyName == "PointsForPAB")
                {
                  configuration.tournament.pointsForPairingAllocatedBye =
                    utility::uintstringconversion
                      ::parse<tournament::points>(propertyValue, 1);
                  usePairingAllocatedByeValue = true;
                }
                else if (propertyName == "Acceleration")
                {
                  // The engine pairs a generated tournament with the Baku
                  // acceleration method (C.04.7) or without acceleration.
                  if (propertyValue == "Baku")
                  {
                    configuration.tournament.bakuAcceleration = true;
                  }
                  else if (propertyValue == "None")
                  {
                    configuration.tournament.bakuAcceleration = false;
                  }
                  else
                  {
                    throw std::invalid_argument("");
                  }
                }
                else if (propertyName == "TieBreaks")
                {
                  // The descriptors are only recorded (record 202): a checker
                  // of the standings knows which ones exist. Keep the line
                  // short and made of the characters descriptors use.
                  if (
                    propertyValue.find_first_not_of(" ") == std::string::npos
                      || propertyValue.length() > maxTieBreaksLength
                      || propertyValue.find_first_not_of(
                           "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
                             "0123456789/:._-, ")
                          != std::string::npos)
                  {
                    throw std::invalid_argument("");
                  }
                  configuration.tournament.tieBreaks = propertyValue;
                }
                else
                {
                  throw FileFormatException(
                    "Unexpected parameter \""
                      + propertyName
                      + "\" in configuration file.");
                }

                if (!stringStream)
                {
                  throw std::invalid_argument("");
                }
              }
              catch (std::invalid_argument &)
              {
                throw FileFormatException(
                  "The value for parameter \""
                    + propertyName
                    + "\" in the configuration file is invalid.");
              }
              catch (std::out_of_range &)
              {
                throw tournament::BuildLimitExceededException(
                  "The value for parameter \""
                    + propertyName
                    + "\" in the configuration file is not supported by this "
                      "build.");
              }
            }
            else
            {
              throw FileFormatException(
                "Error parsing configuration file line: " + buffer);
            }
          }
        } while (innerStream.good());
      }
      if (!inputStream.eof())
      {
        throw FileReaderException("Error loading configuration file.");
      }
    }
  }
}
#endif
