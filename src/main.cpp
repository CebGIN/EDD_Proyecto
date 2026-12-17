#include "./csvReader/csvReader.hpp"
#include "./scenes/scenes.hpp"

#include <guayaba/Guayaba.hpp>

int main() {
  AppState state;
  state.csvPath = "data/test_data.csv";
  state.dataLoaded = false;

  cde::LinkedList<FamilyMember> *members = CSVReader::load(state.csvPath);
  if (members && members->get_size() > 0) {
    state.tree.buildFromList(members);
    state.dataLoaded = true;
  }
  delete members;

  guayaba::SceneManager::get_instance().set_target_fps(30);
  guayaba::SceneManager::get_instance().change_scene(createMainMenu(state));
  guayaba::SceneManager::get_instance().start_running();

  return 0;
}
