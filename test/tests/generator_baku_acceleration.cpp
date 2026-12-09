// A tournament generated with "Acceleration=Baku" is paired with the Baku
// acceleration method (C.04.7), says so in record 192, and the checker finds
// every round consistent. Without it (or with "Acceleration=None") the file has
// no record 192, and the first round pairs differently.
#include <fstream>
#include <iterator>

namespace
{
  std::string generator_baku_acceleration_read(
    const std::filesystem::path &path)
  {
    std::ifstream stream(path, std::ios::binary);
    return std::string(
      std::istreambuf_iterator<char>(stream),
      std::istreambuf_iterator<char>());
  }
}

void TEST_FUNCTION(const testing::Context &context)
{
  const auto exe = context.exe_path.string();
  const auto input =
    (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string();
  const auto baku =
    context.data_folder_path / (STRINGIFY(TEST_ID) ".baku.output");
  const auto plain =
    context.data_folder_path / (STRINGIFY(TEST_ID) ".plain.output");
  const auto none_input =
    (context.data_folder_path / STRINGIFY(TEST_ID) ".none.output").string();
  {
    std::ofstream file(none_input);
    file << "PlayersNumber=12\r\nRoundsNumber=9\r\nAcceleration=None\r\n";
  }

  testing::run(exe + " --dutch -g " + input + " -o " + baku.string() + " -s 5");
  testing::run(
    exe + " --dutch -g " + none_input + " -o " + plain.string() + " -s 5");

  const auto baku_content = generator_baku_acceleration_read(baku);
  const auto plain_content = generator_baku_acceleration_read(plain);
  if (baku_content.find("\r192 FIDE_DUTCH_2026_BAKU\r") == std::string::npos)
  {
    throw std::runtime_error("The Baku file has no record 192.");
  }
  if (plain_content.find("\r192 ") != std::string::npos)
  {
    throw std::runtime_error("The file without acceleration has a record 192.");
  }
  if (baku_content == plain_content)
  {
    throw std::runtime_error("The acceleration did not change the pairings.");
  }
  testing::run(exe + " --dutch " + baku.string() + " -c > /dev/null");
  testing::run(exe + " --dutch " + plain.string() + " -c > /dev/null");
}
