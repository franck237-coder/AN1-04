
*Problème :* garder le meilleur score et la graine entre deux lancements.

*Option A :* une ligne « clé valeur » par donnée.
*Option B :* les valeurs seules, dans un ordre fixe.

*Choix :* option A.

*Raison *: le fichier se comprend à l'œil, l'ordre des lignes ne compte pas,
et on peut ajouter une donnée sans casser les anciennes sauvegardes.
En contrepartie, la lecture doit comparer les noms des clés.