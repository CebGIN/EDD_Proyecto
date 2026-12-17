#ifndef SCENES_HPP
#define SCENES_HPP

#include "../csvReader/csvReader.hpp"
#include "../mafiaFamily/mafiaTree.hpp"

#include <guayaba/Guayaba.hpp>

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace guayaba;

// Shared application state accessible by all scenes
struct AppState {
  MafiaTree tree;
  std::string csvPath;
  bool dataLoaded = false;
};

// Forward declarations of scene-builder functions
inline std::unique_ptr<Node> createMainMenu(AppState &state);
inline std::unique_ptr<Node> createSuccessionScene(AppState &state);
inline std::unique_ptr<Node> createTreeViewScene(AppState &state);
inline std::unique_ptr<Node> createModifyScene(AppState &state);

// ---------------------------------------------------------------------------
// Small UI helpers built on top of GuayabaTUIEngine
// ---------------------------------------------------------------------------

// Full-screen black backdrop so the renderer's default white never leaks.
inline void addBackground(Node &root) {
  NodeRef<PanelContainer> bg =
      root.add_child<PanelContainer>("Background", Vec2{0, 0});
  bg->set_anchor_preset(AnchorPreset::FullRect);
  bg->get_stylebox().set_background_color("BLACK");
}

// Banner rendered with NodeTextMatrix so its padding spaces stay exact.
inline void addBanner(Node &root, const std::string &title) {
  const int width = 78;
  const std::string border(width, '=');
  const int title_width = static_cast<int>(title.size());
  const int pad = title_width < width - 2 ? (width - 2 - title_width) / 2 : 0;
  const int right =
      title_width < width - 2 ? width - 2 - pad - title_width : 0;
  const std::string middle =
      "|" + std::string(pad, ' ') + title + std::string(right, ' ') + "|";

  NodeRef<NodeTextMatrix> banner = root.add_child<NodeTextMatrix>("Banner");
  banner->set_local_position(Vec2{1, 1});
  banner->change_text_color("BRIGHT_YELLOW");
  banner->change_background_color("BLACK");
  banner->set_text({border, middle, border});
}

inline NodeRef<Label> addLabel(Node &parent, const std::string &name, Vec2 pos,
                               Vec2 size, const std::string &text,
                               const std::string &color) {
  NodeRef<Label> label = parent.add_child<Label>(name, pos);
  label->set_size(size);
  label->set_text(text);
  label->set_text_color(color);
  label->set_background_color("BLACK");
  label->get_stylebox().set_background_color("BLACK");
  return label;
}

// Configures all four Button states so hover/press never loses the box.
inline void styleButton(Button *button, const std::string &normal,
                        const std::string &hover = "WHITE",
                        const std::string &pressed = "BRIGHT_WHITE",
                        const std::string &textColor = "BLACK") {
  button->get_stylebox(ButtonState::Normal).set_background_color(normal);
  button->get_stylebox(ButtonState::Normal).set_content_margin(0, 0, 0, 0);
  button->get_stylebox(ButtonState::Hover).set_background_color(hover);
  button->get_stylebox(ButtonState::Hover).set_content_margin(0, 0, 0, 0);
  button->get_stylebox(ButtonState::Pressed).set_background_color(pressed);
  button->get_stylebox(ButtonState::Pressed).set_content_margin(0, 0, 0, 0);
  button->get_stylebox(ButtonState::Disabled)
      .set_background_color("BRIGHT_BLACK");
  button->get_stylebox(ButtonState::Disabled).set_content_margin(0, 0, 0, 0);
  button->set_text_color(ButtonState::Normal, textColor);
  button->set_text_color(ButtonState::Hover, textColor);
  button->set_text_color(ButtonState::Pressed, textColor);
  button->set_text_color(ButtonState::Disabled, "WHITE");
}

inline NodeRef<Button> addButton(Node &parent, const std::string &name,
                                 Vec2 pos, Vec2 size, const std::string &text,
                                 const std::string &normal,
                                 const std::string &hover = "WHITE",
                                 const std::string &pressed = "BRIGHT_WHITE",
                                 const std::string &textColor = "BLACK") {
  NodeRef<Button> button = parent.add_child<Button>(name, pos);
  button->set_size(size);
  button->set_text_align(TextAlign::Center);
  button->set_text(text);
  styleButton(button.get(), normal, hover, pressed, textColor);
  return button;
}

inline void styleToggle(Button *button, bool active,
                        const std::string &activeColor) {
  const std::string normal = active ? activeColor : "BRIGHT_WHITE";
  const std::string hover = active ? activeColor : "WHITE";
  styleButton(button, normal, hover, "BRIGHT_YELLOW", "BLACK");
}

inline NodeRef<LineEdit> addLineEdit(Node &parent, const std::string &name,
                                     Vec2 pos, Vec2 size,
                                     const std::string &placeholder,
                                     int maxLength = 0) {
  NodeRef<LineEdit> edit = parent.add_child<LineEdit>(name, pos);
  edit->set_size(size);
  edit->set_placeholder(placeholder);
  if (maxLength > 0) edit->set_max_length(maxLength);
  edit->get_stylebox().set_background_color("BRIGHT_BLACK");
  edit->get_stylebox().set_content_margin(0, 0, 0, 0);
  edit->set_text_color("BRIGHT_WHITE");
  edit->set_placeholder_color("WHITE");
  edit->set_background_color("BRIGHT_BLACK");
  return edit;
}

inline NodeRef<ListView> addListView(Node &parent, const std::string &name,
                                     Vec2 pos, Vec2 size) {
  NodeRef<ListView> list = parent.add_child<ListView>(name, pos);
  list->set_size(size);
  list->get_stylebox().set_background_color("BLACK");
  list->get_stylebox().set_content_margin(0, 0, 0, 0);
  list->set_text_color("BRIGHT_WHITE");
  list->set_selection_background_color("BRIGHT_BLACK");
  list->set_selection_text_color("BRIGHT_YELLOW");
  return list;
}

// Focuses the field when its scene enters the tree.
class FocusOnEnter : public Script<LineEdit> {
public:
  void on_enter_tree() override {
    if (node) node->grab_focus();
  }
};

// Tab / Shift+Tab moves focus; LineEdit and ListView decline the key so it
// reaches the scene script through the unhandled-input pass.
inline bool handleFocusShortcut(const InputEvent &event) {
  if (event.type == InputEvent::Type::KEY && event.pressed &&
      event.key == Key::TAB) {
    if (event.shift)
      FocusManager::get_instance().focus_prev();
    else
      FocusManager::get_instance().focus_next();
    return true;
  }
  return false;
}

inline void saveToCsv(AppState &state, const NodeRef<Label> &statusLabel) {
  if (!state.dataLoaded) return;
  cde::LinkedList<FamilyMember> list;
  state.tree.toList(list);
  CSVReader::save(state.csvPath, list);
  if (statusLabel) {
    statusLabel->set_text("Estado: Cambios guardados en " + state.csvPath);
    statusLabel->set_text_color("BRIGHT_GREEN");
  }
}

// ---------------------------------------------------------------------------
// Scene scripts (keyboard shortcuts)
// ---------------------------------------------------------------------------

class MainMenuScript : public Script<Node> {
public:
  MainMenuScript(AppState &appState, NodeRef<Label> status)
      : state(appState), statusLabel(status) {}

  void on_unhandled_input(const InputEvent &event) override {
    if (handleFocusShortcut(event)) return;
    if (event.type != InputEvent::Type::KEY || !event.pressed || event.ctrl ||
        event.alt)
      return;

    switch (event.text) {
    case '1':
      SceneManager::get_instance().change_scene(createSuccessionScene(state));
      break;
    case '2':
      if (state.dataLoaded)
        SceneManager::get_instance().change_scene(createTreeViewScene(state));
      break;
    case '3':
      if (state.dataLoaded)
        SceneManager::get_instance().change_scene(createModifyScene(state));
      break;
    case '4':
      saveToCsv(state, statusLabel);
      break;
    case '5':
      SceneManager::get_instance().stop_running();
      break;
    default:
      break;
    }
  }

private:
  AppState &state;
  NodeRef<Label> statusLabel;
};

class BackShortcut : public Script<Node> {
public:
  explicit BackShortcut(AppState &appState) : state(appState) {}

  void on_unhandled_input(const InputEvent &event) override {
    if (leaving) return;
    if (handleFocusShortcut(event)) return;
    if (event.type != InputEvent::Type::KEY || !event.pressed) return;

    if (event.key == Key::ESCAPE || event.text == 'm' || event.text == 'M') {
      leaving = true;
      SceneManager::get_instance().change_scene(createMainMenu(state));
    }
  }

private:
  AppState &state;
  bool leaving = false;
};

// ---------------------------------------------------------------------------
// Scene 1 - Main Menu
// ---------------------------------------------------------------------------

inline std::unique_ptr<Node> createMainMenu(AppState &state) {
  auto root = std::make_unique<Node>("MainMenu");
  addBackground(*root);
  addBanner(*root, "LA FAMILIA - Sistema de Sucesion");

  const std::string statusText =
      state.dataLoaded ? "Estado: Datos cargados desde " + state.csvPath
                       : "Estado: Sin datos cargados";
  NodeRef<Label> statusLabel =
      addLabel(*root, "StatusLabel", Vec2{2, 5}, Vec2{76, 1}, statusText, "CYAN");

  NodeRef<Button> btnSuccession =
      addButton(*root, "BtnSuccession", Vec2{5, 8}, Vec2{44, 1},
                "[1] Ver linea de sucesion", "BRIGHT_GREEN");
  NodeRef<Button> btnTreeView =
      addButton(*root, "BtnTreeView", Vec2{5, 10}, Vec2{44, 1},
                "[2] Ver arbol completo (jerarquia)", "BRIGHT_MAGENTA");
  NodeRef<Button> btnModify =
      addButton(*root, "BtnModify", Vec2{5, 12}, Vec2{44, 1},
                "[3] Modificar miembro de la familia", "BRIGHT_CYAN");
  NodeRef<Button> btnSave =
      addButton(*root, "BtnSave", Vec2{5, 14}, Vec2{44, 1},
                "[4] Guardar cambios al CSV", "BRIGHT_YELLOW");
  NodeRef<Button> btnExit =
      addButton(*root, "BtnExit", Vec2{5, 16}, Vec2{44, 1}, "[5] Salir",
                "BRIGHT_RED");

  btnSuccession->connect_signal("clicked", [&state]() {
    SceneManager::get_instance().change_scene(createSuccessionScene(state));
  });
  btnTreeView->connect_signal("clicked", [&state]() {
    if (!state.dataLoaded) return;
    SceneManager::get_instance().change_scene(createTreeViewScene(state));
  });
  btnModify->connect_signal("clicked", [&state]() {
    if (!state.dataLoaded) return;
    SceneManager::get_instance().change_scene(createModifyScene(state));
  });
  btnSave->connect_signal("clicked",
                          [&state, statusLabel]() {
                            saveToCsv(state, statusLabel);
                          });
  btnExit->connect_signal("clicked",
                          []() { SceneManager::get_instance().stop_running(); });

  addLabel(*root, "Hint", Vec2{2, 19}, Vec2{76, 1},
           "Usa el raton, Tab + Enter o las teclas [1-5] para navegar.",
           "WHITE");

  root->attach_script<MainMenuScript>(state, statusLabel);
  return root;
}

// ---------------------------------------------------------------------------
// Scene 2 - Succession Line
// ---------------------------------------------------------------------------

inline std::unique_ptr<Node> createSuccessionScene(AppState &state) {
  auto root = std::make_unique<Node>("SuccessionScene");
  addBackground(*root);
  addBanner(*root, "Linea de Sucesion Actual");

  NodeRef<Button> btnBack =
      addButton(*root, "BtnBack", Vec2{56, 4}, Vec2{22, 1},
                "[M] Volver al menu", "BRIGHT_RED");
  btnBack->connect_signal("clicked", [&state]() {
    SceneManager::get_instance().change_scene(createMainMenu(state));
  });

  if (!state.dataLoaded) {
    addLabel(*root, "NoData", Vec2{2, 6}, Vec2{76, 1},
             "No hay datos cargados.", "BRIGHT_RED");
  } else {
    cde::LinkedList<FamilyMember> succession;
    state.tree.getSuccessionLine(succession);

    std::vector<std::string> rows;
    std::vector<uint16_t> rowColors;
    const uint16_t yellow = Color::from_name("BRIGHT_YELLOW");
    const uint16_t white = Color::from_name("BRIGHT_WHITE");
    const uint16_t red = Color::from_name("BRIGHT_RED");
    const uint16_t plain = Color::from_name("WHITE");

    auto pad = [](const std::string &s, int w) {
      return s.size() >= static_cast<size_t>(w)
                 ? s.substr(0, w)
                 : s + std::string(w - s.size(), ' ');
    };
    auto ipad = [&pad](int n, int w) {
      std::stringstream ss;
      ss << n;
      return pad(ss.str(), w);
    };

    rows.push_back(
        "  # | ID  | Nombre              | Apellido            | Gen | Edad | Jefe");
    rowColors.push_back(white);
    rows.push_back(std::string(74, '-'));
    rowColors.push_back(plain);

    int rank = 1;
    int sz = succession.get_size();
    for (int i = 0; i < sz; ++i) {
      FamilyMember m = succession.get(i);
      std::string row = "  " + ipad(rank, 2) + "| " + ipad(m.id, 3) + " | " +
                        pad(m.name, 19) + " | " + pad(m.last_name, 19) + " | " +
                        std::string(1, m.gender) + "   | " + ipad(m.age, 4) +
                        " | " + (m.is_boss ? "SI" : "  ");
      rows.push_back(row);
      rowColors.push_back(m.is_boss ? yellow : white);
      ++rank;
    }

    if (sz == 0) {
      rows.push_back("  No hay miembros vivos y libres.");
      rowColors.push_back(red);
    }

    NodeRef<ListView> list =
        addListView(*root, "SuccessionList", Vec2{2, 6}, Vec2{76, 13});
    list->set_items(rows);
    for (int i = 0; i < static_cast<int>(rowColors.size()); ++i) {
      list->set_item_color(i, rowColors[i]);
    }
  }

  addLabel(*root, "Hint", Vec2{2, 19}, Vec2{76, 1},
           "Rueda del raton o flechas (con la lista enfocada) para desplazarse.",
           "WHITE");

  root->attach_script<BackShortcut>(state);
  return root;
}

// ---------------------------------------------------------------------------
// Scene 2.5 - Indented Tree View
// ---------------------------------------------------------------------------

inline std::unique_ptr<Node> createTreeViewScene(AppState &state) {
  auto root = std::make_unique<Node>("TreeViewScene");
  addBackground(*root);
  addBanner(*root, "Jerarquia Familiar Completa");

  NodeRef<Button> btnBack =
      addButton(*root, "BtnBack", Vec2{56, 4}, Vec2{22, 1},
                "[M] Volver al menu", "BRIGHT_RED");
  btnBack->connect_signal("clicked", [&state]() {
    SceneManager::get_instance().change_scene(createMainMenu(state));
  });

  if (!state.dataLoaded) {
    addLabel(*root, "NoData", Vec2{2, 6}, Vec2{76, 1},
             "No hay datos cargados.", "BRIGHT_RED");
  } else {
    cde::LinkedList<std::string> indentedTree;
    state.tree.toIndentedList(indentedTree);

    std::vector<std::string> rows;
    std::vector<uint16_t> rowColors;
    const uint16_t yellow = Color::from_name("BRIGHT_YELLOW");
    const uint16_t brightRed = Color::from_name("BRIGHT_RED");
    const uint16_t red = Color::from_name("RED");
    const uint16_t white = Color::from_name("BRIGHT_WHITE");

    int sz = indentedTree.get_size();
    for (int i = 0; i < sz; ++i) {
      std::string line = indentedTree.get(i);
      uint16_t color = white;
      if (line.find("[BOSS]") != std::string::npos)
        color = yellow;
      else if (line.find("[MUERTO]") != std::string::npos)
        color = brightRed;
      else if (line.find("[CARCEL]") != std::string::npos)
        color = red;
      rows.push_back(line);
      rowColors.push_back(color);
    }

    if (sz == 0) {
      rows.push_back("  El arbol esta vacio.");
      rowColors.push_back(brightRed);
    }

    NodeRef<ListView> list =
        addListView(*root, "TreeList", Vec2{2, 6}, Vec2{76, 13});
    list->set_items(rows);
    for (int i = 0; i < static_cast<int>(rowColors.size()); ++i) {
      list->set_item_color(i, rowColors[i]);
    }
  }

  addLabel(*root, "Hint", Vec2{2, 19}, Vec2{76, 1},
           "Rueda del raton o flechas (con la lista enfocada) para desplazarse.",
           "WHITE");

  root->attach_script<BackShortcut>(state);
  return root;
}

// ---------------------------------------------------------------------------
// Scene 3 - Modify Member
// ---------------------------------------------------------------------------

inline std::unique_ptr<Node> createModifyScene(AppState &state) {
  auto root = std::make_unique<Node>("ModifyScene");
  addBackground(*root);
  addBanner(*root, "Modificar Miembro de la Familia");

  NodeRef<Button> btnBack =
      addButton(*root, "BtnBack", Vec2{56, 4}, Vec2{22, 1},
                "[M] Volver al menu", "BRIGHT_RED");
  btnBack->connect_signal("clicked", [&state]() {
    SceneManager::get_instance().change_scene(createMainMenu(state));
  });

  NodeRef<Label> prompt =
      addLabel(*root, "Prompt", Vec2{2, 5}, Vec2{38, 1},
               "Ingresa el ID del miembro a modificar:", "BRIGHT_WHITE");
  NodeRef<LineEdit> idEdit =
      addLineEdit(*root, "IdEdit", Vec2{41, 5}, Vec2{10, 1}, "ID", 8);
  NodeRef<Button> btnSearch =
      addButton(*root, "BtnSearch", Vec2{53, 5}, Vec2{10, 1}, "Buscar",
                "BRIGHT_CYAN");
  idEdit->attach_script<FocusOnEnter>();

  NodeRef<Label> statusLabel =
      addLabel(*root, "StatusLabel", Vec2{2, 7}, Vec2{76, 1},
               "Status: Esperando ID...", "BRIGHT_YELLOW");

  struct ModState {
    int memberId = -1;
    std::string name;
    std::string lastName;
    char gender = 'H';
    int age = 0;
    bool isDead = false;
    bool inJail = false;
  };
  auto mS = std::make_shared<ModState>();

  // Hidden editing panel, shown once a member ID is found.
  NodeRef<Node> editor = root->add_child<Node>("Editor");
  editor->set_visible(false);
  Node &ed = *editor.get();

  addLabel(ed, "NameLabel", Vec2{2, 9}, Vec2{11, 1}, "Nombre:", "BRIGHT_WHITE");
  NodeRef<LineEdit> nameEdit =
      addLineEdit(ed, "NameEdit", Vec2{14, 9}, Vec2{34, 1}, "Nombre", 40);

  addLabel(ed, "LastNameLabel", Vec2{2, 11}, Vec2{11, 1}, "Apellido:",
           "BRIGHT_WHITE");
  NodeRef<LineEdit> lastEdit =
      addLineEdit(ed, "LastNameEdit", Vec2{14, 11}, Vec2{34, 1}, "Apellido", 40);

  addLabel(ed, "GenderLabel", Vec2{2, 13}, Vec2{11, 1}, "Genero:",
           "BRIGHT_WHITE");
  NodeRef<Button> btnH =
      addButton(ed, "btnH", Vec2{14, 13}, Vec2{16, 1}, "[ Hombre (H) ]",
                "BRIGHT_WHITE");
  NodeRef<Button> btnM =
      addButton(ed, "btnM", Vec2{32, 13}, Vec2{16, 1}, "[ Mujer (M) ]",
                "BRIGHT_WHITE");

  addLabel(ed, "AgeLabel", Vec2{2, 15}, Vec2{11, 1}, "Edad:", "BRIGHT_WHITE");
  NodeRef<LineEdit> ageEdit =
      addLineEdit(ed, "AgeEdit", Vec2{14, 15}, Vec2{10, 1}, "Edad", 3);

  addLabel(ed, "DeadLabel", Vec2{2, 17}, Vec2{11, 1}, "Muerto?",
           "BRIGHT_WHITE");
  NodeRef<Button> btnDeadSi = addButton(ed, "btnDeadSi", Vec2{14, 17},
                                        Vec2{6, 1}, "SI", "BRIGHT_WHITE");
  NodeRef<Button> btnDeadNo = addButton(ed, "btnDeadNo", Vec2{22, 17},
                                        Vec2{6, 1}, "NO", "BRIGHT_WHITE");

  addLabel(ed, "JailLabel", Vec2{2, 19}, Vec2{11, 1}, "Carcel?",
           "BRIGHT_WHITE");
  NodeRef<Button> btnJailSi = addButton(ed, "btnJailSi", Vec2{14, 19},
                                        Vec2{6, 1}, "SI", "BRIGHT_WHITE");
  NodeRef<Button> btnJailNo = addButton(ed, "btnJailNo", Vec2{22, 19},
                                        Vec2{6, 1}, "NO", "BRIGHT_WHITE");

  auto updateG = [mS, btnH, btnM]() {
    styleToggle(btnH.get(), mS->gender == 'H', "BRIGHT_GREEN");
    styleToggle(btnM.get(), mS->gender == 'M', "BRIGHT_GREEN");
  };
  auto updateD = [mS, btnDeadSi, btnDeadNo]() {
    styleToggle(btnDeadSi.get(), mS->isDead, "BRIGHT_RED");
    styleToggle(btnDeadNo.get(), !mS->isDead, "BRIGHT_GREEN");
  };
  auto updateJ = [mS, btnJailSi, btnJailNo]() {
    styleToggle(btnJailSi.get(), mS->inJail, "BRIGHT_RED");
    styleToggle(btnJailNo.get(), !mS->inJail, "BRIGHT_GREEN");
  };

  btnH->connect_signal("clicked", [mS, updateG]() {
    mS->gender = 'H';
    updateG();
  });
  btnM->connect_signal("clicked", [mS, updateG]() {
    mS->gender = 'M';
    updateG();
  });
  btnDeadSi->connect_signal("clicked", [mS, updateD]() {
    mS->isDead = true;
    updateD();
  });
  btnDeadNo->connect_signal("clicked", [mS, updateD]() {
    mS->isDead = false;
    updateD();
  });
  btnJailSi->connect_signal("clicked", [mS, updateJ]() {
    mS->inJail = true;
    updateJ();
  });
  btnJailNo->connect_signal("clicked", [mS, updateJ]() {
    mS->inJail = false;
    updateJ();
  });

  auto doLookup = [&state, mS, idEdit, statusLabel, prompt, editor, nameEdit,
                   lastEdit, ageEdit, updateG, updateD, updateJ]() {
    const std::string idText = idEdit->get_text();
    int id = -1;
    try {
      std::size_t parsed = 0;
      id = std::stoi(idText, &parsed);
      if (parsed != idText.size() || id < 0) id = -1;
    } catch (...) {
      id = -1;
    }

    FamilyMember *member =
        id >= 0 ? state.tree.findMemberById(id) : nullptr;
    if (!member) {
      statusLabel->set_text("Status: ERROR - ID " + std::to_string(id) +
                            " no encontrado!");
      statusLabel->set_text_color("BRIGHT_RED");
      return;
    }

    mS->memberId = id;
    mS->name = member->name;
    mS->lastName = member->last_name;
    mS->gender = member->gender;
    mS->age = member->age;
    mS->isDead = member->is_dead;
    mS->inJail = member->in_jail;

    prompt->set_text("Miembro encontrado. Editando:");
    prompt->set_text_color("BRIGHT_GREEN");
    statusLabel->set_text("Status: Editando ID " + std::to_string(id) +
                          " (" + mS->name + " " + mS->lastName + ").");
    statusLabel->set_text_color("BRIGHT_CYAN");

    nameEdit->set_text(mS->name);
    nameEdit->set_caret(nameEdit->get_text().size());
    lastEdit->set_text(mS->lastName);
    lastEdit->set_caret(lastEdit->get_text().size());
    ageEdit->set_text(std::to_string(mS->age));
    ageEdit->set_caret(ageEdit->get_text().size());
    updateG();
    updateD();
    updateJ();
    editor->set_visible(true);
    nameEdit->grab_focus();
  };

  btnSearch->connect_signal("clicked", doLookup);
  idEdit->connect_signal<std::string>(
      "text_submitted", [doLookup](std::string) { doLookup(); });

  auto doSave = [&state, mS, nameEdit, lastEdit, ageEdit, statusLabel]() {
    const std::string newName = nameEdit->get_text();
    const std::string newLast = lastEdit->get_text();
    if (newName.empty() || newLast.empty()) {
      statusLabel->set_text(
          "Status: ERROR - Nombre y apellido no pueden estar vacios.");
      statusLabel->set_text_color("BRIGHT_RED");
      return;
    }

    int newAge = 0;
    try {
      const std::string rawAge = ageEdit->get_text();
      std::size_t parsed = 0;
      newAge = std::stoi(rawAge, &parsed);
      if (parsed != rawAge.size() || newAge < 0)
        throw std::invalid_argument("age");
    } catch (...) {
      statusLabel->set_text("Status: ERROR - Edad invalida.");
      statusLabel->set_text_color("BRIGHT_RED");
      return;
    }

    state.tree.updateMember(mS->memberId, newName, newLast, mS->gender,
                            newAge, mS->isDead, mS->inJail);
    SceneManager::get_instance().change_scene(createMainMenu(state));
  };

  NodeRef<Button> btnSave =
      addButton(ed, "btnSave", Vec2{2, 21}, Vec2{32, 1},
                "[ GUARDAR CAMBIOS Y VOLVER ]", "BRIGHT_YELLOW");
  btnSave->connect_signal("clicked", doSave);

  NodeRef<Button> btnCancel =
      addButton(ed, "btnCancel", Vec2{36, 21}, Vec2{14, 1}, "[ CANCELAR ]",
                "BRIGHT_WHITE");
  btnCancel->connect_signal("clicked", [&state]() {
    SceneManager::get_instance().change_scene(createMainMenu(state));
  });

  root->attach_script<BackShortcut>(state);
  return root;
}

#endif // SCENES_HPP
