// C.04.4.2 1.6 (version applying from 1 February 2026): with 4 rounds the
// first 2 rounds are seeding rounds, paired with the Dutch system. The Burstein
// pairing of round 1 must equal the Dutch pairing.
void TEST_FUNCTION(const testing::Context &context)
{
  const auto burstein_path =
    context.data_folder_path / STRINGIFY(TEST_ID) ".output";
  const auto dutch_path =
    context.data_folder_path / STRINGIFY(TEST_ID) ".dutch.output";
  testing::run(
    context.exe_path.string()
    + " --burstein "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string()
    + " -p "
    + burstein_path.string());
  testing::run(
    context.exe_path.string()
    + " --dutch "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string()
    + " -p "
    + dutch_path.string());
  testing::assert_file_content_matches(burstein_path, dutch_path);
  testing::assert_file_content_matches(
    burstein_path,
    context.data_folder_path / STRINGIFY(TEST_ID) ".output.expected");
}
