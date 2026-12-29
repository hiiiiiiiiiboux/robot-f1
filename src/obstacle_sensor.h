#ifndef OBSTACLE_SENSOR_H
#define OBSTACLE_SENSOR_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @file obstacle_sensor.h
 * @brief Module de gestion des capteurs d'obstacle ultrason (HC-SR04)
 */

/**
 * @brief Initialise les capteurs US et effectue une première acquisition de distance.
 * 
 * Cette fonction garantit que les capteurs de distance sont opérationnels
 * dès le démarrage du robot.
 */
void obstacle_sensor_init(void);

/**
 * @brief Indique si un obstacle bloque la trajectoire directe du robot (en face)
 * 
 * Permet à la machine d'état principale de décider instantanément d'un
 * arrêt d'urgence ou d'une manœuvre d'évitement sans avoir à interpréter
 * une distance brute.
 * 
 * @return true si un obstacle franchit le seuil critique de sécurité (OBSTACLE_DISTANCE_MAX_CM), false sinon.
 */
bool obstacle_is_detected(void);

/**
 * @brief Fournit la distance séparant le capteur à l'avant du robot du premier obstacle détecté.
 * 
 * Actualise les variables locales [ _derniere_distance_cm;  _etat_obstacle ]
 * Permet au système de navigation d'adapter progressivement l'allure
 * ou d'anticiper une décélération à l'approche d'un obstacle
 * 
 * @return Distance en centimètres (valeur saturée au maximum si aucun obstacle n'est en vue).
 */
uint16_t obstacle_get_distance_cm(void);

#endif // OBSTACLE_SENSOR_H