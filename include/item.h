#ifndef ITEM_H
#define ITEM_H

#include "common.h"

struct Player;

typedef struct {
    int id;
    char name[MAX_NAME_LENGTH];
    char description[MAX_DESC_LENGTH];
    ItemType type;
    ItemRarity rarity;
    int damageBonus;
    int defenseBonus;
    int healthBonus;
    int quantity;
    bool isUsable;
} Item;

typedef struct {
    Item items[DEFAULT_INVENTORY_CAPACITY];
    int itemCount;
    int capacity;
} Inventory;

typedef struct {
    Item slots[SLOT_COUNT];
    bool hasItem[SLOT_COUNT];
} Equipment;

Item item_create(int id, const char *name, ItemType type, ItemRarity rarity,
                 int dmgBonus, int defBonus, int hpBonus, int quantity, bool isUsable);

ActionResult inventory_init(Inventory *inv, int capacity);
ActionResult inventory_add_item(Inventory *inv, const Item *item);
ActionResult inventory_remove_item(Inventory *inv, int itemId, int quantity);
Item *inventory_find_item(Inventory *inv, int itemId);
const Item *inventory_find_item_const(const Inventory *inv, int itemId);
bool inventory_is_full(const Inventory *inv);

ActionResult item_use(struct Player *player, int itemId);
ActionResult equipment_equip(struct Player *player, int itemId);
ActionResult equipment_unequip(struct Player *player, EquipmentSlot slot);
ActionResult item_type_to_slot(ItemType type, EquipmentSlot *outSlot);

#endif // ITEM_H