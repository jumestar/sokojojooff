#pragma once

#include <SFML/System/Vector2.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

enum class Direction { Up, Down, Left, Right };

/*
Résout un niveau avec l'algorithme A*.

Un état = la position des caisses + la zone où le joueur peut marcher. On
n'explore que les poussées de caisses, pas chaque pas du joueur, ce qui réduit
énormément le nombre d'états. Les pas sont reconstitués à la fin.
*/
class AI {
public:
    AI(const std::vector<std::string>& map,
       const std::vector<sf::Vector2i>& objectifs,
       const std::vector<sf::Vector2i>& boites,
       sf::Vector2i joueur);

    // Déplacements à jouer, ou std::nullopt si aucune solution n'a été trouvée
    std::optional<std::vector<Direction>> resoudre();

    // Vrai si la dernière recherche s'est arrêtée à la limite d'états : le
    // niveau est alors peut-être soluble quand même.
    bool limiteAtteinte() const { return limiteAtteinte_; }
    std::size_t etatsExplores() const { return etatsExplores_; }

private:
    static const std::size_t MAX_ETATS = 500000;
    static const int IMPOSSIBLE = 1000000;
    // Poids de l'heuristique : au-dessus de 1, la recherche est bien plus rapide
    // mais la solution n'est plus garantie la plus courte.
    static const int POIDS = 2;

    // La grille est stockée à plat avec une bordure de murs : aucune
    // vérification de limites n'est nécessaire ensuite.
    int largeur_;
    int pas_[4];  // décalage d'indice pour chaque Direction
    std::vector<char> mur_;
    std::vector<char> estObjectif_;
    std::vector<int> objectifs_;
    std::vector<int> boites_;
    int joueur_;

    // distances_[o][c] : poussées minimales pour amener une caisse de c à l'objectif o
    std::vector<std::vector<int>> distances_;

    bool limiteAtteinte_{false};
    std::size_t etatsExplores_{0};

    int indice(sf::Vector2i p) const { return (p.y + 1) * largeur_ + p.x + 1; }
    void calculerDistances();
    int heuristique(const std::u16string& etat) const;
    bool estBloquee(int caisse, const std::vector<char>& occupe) const;
    std::vector<Direction> marcher(int depart, int arrivee, const std::vector<char>& occupe) const;
};
