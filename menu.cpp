#include "menu.hpp"
#include "carte.hpp"
#include "main.hpp"

#include <iostream>

namespace {

std::string formaterTemps(sf::Time temps) {
    const int secondes = static_cast<int>(temps.asSeconds());
    const std::string s = std::to_string(secondes % 60);
    const std::string m = std::to_string(secondes / 60);
    return (m.size() < 2 ? "0" + m : m) + ":" + (s.size() < 2 ? "0" + s : s);
}

char versLettre(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::Left:  return 'G';
        case sf::Keyboard::Right: return 'D';
        case sf::Keyboard::Up:    return 'H';
        case sf::Keyboard::Down:  return 'B';
        default:                  return '?';
    }
}

}  // namespace

Menu::Menu(sf::RenderWindow& window) : m_window(window), mainOptions{"Jouer", "Quitter"} {
    if (!m_font.loadFromFile("res/PressStart2P-Regular.ttf"))
        std::cerr << "Erreur lors du chargement de la police" << std::endl;

    for (std::size_t i = 0; i < Carte::levelFiles.size(); ++i)
        levelOptions.push_back("Niveau " + std::to_string(i + 1));
    levelOptions.push_back("Retour");
}

void Menu::drawText(const std::string& texte, unsigned int taille, float x, float y, sf::Color couleur) {
    sf::Text text(texte, m_font, taille);
    text.setFillColor(couleur);
    text.setPosition(x, y);
    m_window.draw(text);
}

void Menu::drawCentered(const std::string& texte, unsigned int taille, float y, sf::Color couleur) {
    const float largeur = sf::Text(texte, m_font, taille).getLocalBounds().width;
    drawText(texte, taille, static_cast<float>(static_cast<int>((W_WIDTH - largeur) / 2)), y, couleur);
}

void Menu::drawMenu() {
    m_window.clear();
    drawCentered("SOKOJOJO!", 50, 50);

    const auto& liste = options();
    const float ecart = isLevelSelection ? 60.f : 100.f;
    for (std::size_t i = 0; i < liste.size(); ++i) {
        const bool choisi = static_cast<int>(i) == selectedOption;
        drawCentered(liste[i], 30, 150 + i * ecart, choisi ? sf::Color::Yellow : sf::Color::White);
    }
    drawCentered("Haut / Bas : choisir   Entree : valider", 14, W_HEIGHT - 40.f, sf::Color(150, 150, 150));
    m_window.display();
}

void Menu::handleInput(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;

    const int nb = static_cast<int>(options().size());
    switch (event.key.code) {
        case sf::Keyboard::Up:
            selectedOption = (selectedOption - 1 + nb) % nb;
            break;
        case sf::Keyboard::Down:
            selectedOption = (selectedOption + 1) % nb;
            break;
        case sf::Keyboard::Escape:
            if (isLevelSelection) {
                isLevelSelection = false;
                selectedOption = 0;
            }
            break;
        case sf::Keyboard::Enter:
            if (!isLevelSelection) {
                if (selectedOption == 0) isLevelSelection = true;
                else m_window.close();
            } else if (selectedOption == nb - 1) {  // "Retour"
                isLevelSelection = false;
                selectedOption = 0;
            } else {
                isRunning = true;
            }
            break;
        default:
            break;
    }
}

void Menu::addInputs(sf::Keyboard::Key key) {
    if (recentInputs.size() >= 20)
        recentInputs.erase(recentInputs.begin());  // supprime la plus ancienne
    recentInputs.push_back(key);
}

void Menu::drawHud(const std::string& nomNiveau, int nbCoups, sf::Time temps, const std::string& message) {
    drawText("Restart : R  IA : I  Menu : Echap", 14, 10, 10);

    // Les 20 dernières touches, sur deux lignes de 10
    std::string lignes[2] = {"Inputs : ", "         "};
    for (std::size_t i = 0; i < recentInputs.size(); ++i) {
        lignes[i / 10] += versLettre(recentInputs[i]);
        lignes[i / 10] += ' ';
    }
    drawText(lignes[0], 14, 10, 34);
    drawText(lignes[1], 14, 10, 58);

    drawText("Niveau : " + nomNiveau, 14, 560, 10);
    drawText("Coups : " + std::to_string(nbCoups), 14, 560, 34);
    drawText("Temps : " + formaterTemps(temps), 14, 560, 58);
    drawText(message, 14, 900, 34, sf::Color::Yellow);
}

void Menu::showVictory(int nbCoups, sf::Time temps) {
    // Oublie les touches pressées avant l'apparition de l'écran
    sf::Event event;
    while (m_window.pollEvent(event))
        if (event.type == sf::Event::Closed) m_window.close();

    sf::Clock horloge;
    while (m_window.isOpen() && horloge.getElapsedTime() < sf::seconds(3)) {
        while (m_window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) m_window.close();
            if (event.type == sf::Event::KeyPressed) return;
        }
        m_window.clear();
        drawCentered("VICTOIRE !", 50, 320, sf::Color::Green);
        drawCentered("Coups : " + std::to_string(nbCoups) + "   Temps : " + formaterTemps(temps), 20, 420);
        m_window.display();
    }
}
