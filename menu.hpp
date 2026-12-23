#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class Menu {
public:
    explicit Menu(sf::RenderWindow& window);

    void drawMenu();
    void handleInput(const sf::Event& event);

    int getSelectedOption() const { return selectedOption; }  // option surlignée
    bool getRunning() const { return isRunning; }             // un niveau est lancé
    void setRunning(bool running) { isRunning = running; }

    // Bandeau affiché pendant une partie
    void drawHud(const std::string& nomNiveau, int nbCoups, sf::Time temps, const std::string& message);
    void addInputs(sf::Keyboard::Key key);
    void resetInputs() { recentInputs.clear(); }

    // Écran de victoire : reste affiché 3 secondes ou jusqu'à l'appui d'une touche
    void showVictory(int nbCoups, sf::Time temps);

private:
    sf::RenderWindow& m_window;
    sf::Font m_font;

    bool isRunning{false};
    bool isLevelSelection{false};
    int selectedOption{0};

    std::vector<std::string> mainOptions;
    std::vector<std::string> levelOptions;
    std::vector<sf::Keyboard::Key> recentInputs;

    const std::vector<std::string>& options() const { return isLevelSelection ? levelOptions : mainOptions; }
    void drawText(const std::string& texte, unsigned int taille, float x, float y, sf::Color couleur = sf::Color::White);
    void drawCentered(const std::string& texte, unsigned int taille, float y, sf::Color couleur = sf::Color::White);
};
