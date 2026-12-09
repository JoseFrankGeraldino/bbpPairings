// "TieBreaks" in the generator configuration is written as record 202, so
// that a checker of the standings knows the tie-breaks of the generated
// tournament. The engine does not compute them.
#include <fstream>
#include <iterator>

void TEST_FUNCTION(const testing::Context &context)
{
  const auto output_path =
    context.data_folder_path / (STRINGIFY(TEST_ID) ".output");
  testing::run(
    context.exe_path.string()
    + " --dutch -g "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string()
    + " -o "
    + output_path.string()
    + " -s 3");
  std::ifstream stream(output_path, std::ios::binary);
  const std::string content{
    std::istreambuf_iterator<char>(stream),
    std::istreambuf_iterator<char>() };
  if (content.find("\r202 PTS BH/C1 BH SB DE\r") == std::string::npos)
  {
    throw std::runtime_error(
      "File " + output_path.string() + " does not contain record 202.");
  }
}
