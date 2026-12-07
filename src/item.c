#include "item.h"
#include "player.h"
#include <string.h>

Item item_create(int id, const char *name, ItemType type, ItemRarity rarity,
                 int dmgBonus, int defBonus, int hpBonus, int quantity, bool isUsable) {
    Item item;
    memset(&item, 0, sizeof(Item));

    item.id = id;
    if (name != NULL) {
        strncpy(item.name, name, MAX_NAME_LENGTH - 1);
        item.name[MAX_NAME_LENGTH - 1] = '\0';
    }
    item.type = type;
    item.rarity = rarity;
    item.damageBonus = dmgBonus;
    item.defenseBonus = defBonus;
    item.healthBonus = hpBonus;
    item.quantity = (quantity > 0) ? quantity : 1;
    item.isUsable = isUsable;

    return item;
}

ActionResult inventory_init(Inventory *inv, int capacity) {
    if (inv == NULL) {
        return RESULT_ERR_NULL;
    }
    if (capacity <= 0 || capacity > DEFAULT_INVENTORY_CAPACITY) {
        return RESULT_ERR_INVALID_ARG;
    }

    memset(inv, 0, sizeof(Inventory));
    inv->itemCount = 0;
    inv->capacity = capacity;
    return RESULT_OK;
}

bool inventory_is_full(const Inventory *inv) {
    if (inv == NULL) {
        return true;
    }
    return inv->itemCount >= inv->capacity;
}

Item *inventory_find_item(Inventory *inv, int itemId) {
    if (inv == NULL) {
        return NULL;
    }
    for (int i = 0; i < inv->itemCount; ++i) {
        if (inv->items[i].id == itemId) {
            return &inv->items[i];
        }
    }
    return NULL;
}

const Item *inventory_find_item_const(const Inventory *inv, int itemId) {
    if (inv == NULL) {
        return NULL;
    }
    for (int i = 0; i < inv->itemCount; ++i) {
        if (inv->items[i].id == itemId) {
            return &inv->items[i];
        }
    }
    return NULL;
}

ActionResult inventory_add_item(Inventory *inv, const Item *item) {
    if (inv == NULL || item == NULL) {
        return RESULT_ERR_NULL;
    }
    if (item->quantity <= 0) {
        return RESULT_ERR_INVALID_ARG;
    }

    if (item->isUsable) {
        Item *existing = inventory_find_item(inv, item->id);
        if (existing != NULL) {
            if (existing->quantity + item->quantity <= MAX_ITEM_STACK) {
                existing->quantity += item->quantity;
                return RESULT_OK;
            }
        }
    }

    if (inventory_is_full(inv)) {
        return RESULT_ERR_FULL;
    }

    inv->items[inv->itemCount] = *item;
    inv->itemCount++;
    return RESULT_OK;
}

ActionResult inventory_remove_item(Inventory *inv, int itemId, int quantity) {
    if (inv == NULL) {
        return RESULT_ERR_NULL;
    }
    if (quantity <= 0) {
        return RESULT_ERR_INVALID_ARG;
    }

    int foundIndex = -1;
    for (int i = 0; i < inv->itemCount; ++i) {
        if (inv->items[i].id == itemId) {
            foundIndex = i;
            break;
        }
    }

    if (foundIndex == -1) {
        return RESULT_ERR_NOT_FOUND;
    }

    if (inv->items[foundIndex].quantity > quantity) {
        inv->items[foundIndex].quantity -= quantity;
        return RESULT_OK;
    }

    for (int i = foundIndex; i < inv->itemCount - 1; ++i) {
        inv->items[i] = inv->items[i + 1];
    }
    memset(&inv->items[inv->itemCount - 1], 0, sizeof(Item));
    inv->itemCount--;

    return RESULT_OK;
}

ActionResult item_use(Player *player, int itemId) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (!player_is_alive(player)) {
        return RESULT_ERR_DEAD;
    }

    Item *item = inventory_find_item(&player->inventory, itemId);
    if (item == NULL) {
        return RESULT_ERR_NOT_FOUND;
    }
    if (!item->isUsable) {
        return RESULT_ERR_NOT_USABLE;
    }

    if (item->type == ITEM_POTION && item->healthBonus > 0) {
        ActionResult healRes = player_heal(player, item->healthBonus);
        if (healRes != RESULT_OK) {
            return healRes;
        }
    }

    return inventory_remove_item(&player->inventory, itemId, 1);
}

ActionResult item_type_to_slot(ItemType type, EquipmentSlot *outSlot) {
    if (outSlot == NULL) {
        return RESULT_ERR_NULL;
    }

    switch (type) {
        case ITEM_WEAPON:
            *outSlot = SLOT_WEAPON;
            return RESULT_OK;
        case ITEM_ARMOR:
            *outSlot = SLOT_ARMOR;
            return RESULT_OK;
        case ITEM_HELMET:
            *outSlot = SLOT_HELMET;
            return RESULT_OK;
        case ITEM_SHIELD:
            *outSlot = SLOT_SHIELD;
            return RESULT_OK;
        case ITEM_ACCESSORY:
            *outSlot = SLOT_ACCESSORY;
            return RESULT_OK;
        default:
            return RESULT_ERR_NOT_EQUIPPABLE;
    }
}

ActionResult equipment_equip(Player *player, int itemId) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }

    Item *invItem = inventory_find_item(&player->inventory, itemId);
    if (invItem == NULL) {
        return RESULT_ERR_NOT_FOUND;
    }

    EquipmentSlot slot;
    ActionResult slotRes = item_type_to_slot(invItem->type, &slot);
    if (slotRes != RESULT_OK) {
        return slotRes;
    }

    Item newEquip = *invItem;
    newEquip.quantity = 1;

    ActionResult remRes = inventory_remove_item(&player->inventory, itemId, 1);
    if (remRes != RESULT_OK) {
        return remRes;
    }

    if (player->equipment.hasItem[slot]) {
        Item oldEquip = player->equipment.slots[slot];
        ActionResult addRes = inventory_add_item(&player->inventory, &oldEquip);
        if (addRes != RESULT_OK) {
            inventory_add_item(&player->inventory, &newEquip);
            return addRes;
        }
    }

    player->equipment.slots[slot] = newEquip;
    player->equipment.hasItem[slot] = true;

    player_recalculate_stats(player);
    return RESULT_OK;
}

ActionResult equipment_unequip(Player *player, EquipmentSlot slot) {
    if (player == NULL) {
        return RESULT_ERR_NULL;
    }
    if (slot < SLOT_WEAPON || slot >= SLOT_COUNT) {
        return RESULT_ERR_INVALID_SLOT;
    }
    if (!player->equipment.hasItem[slot]) {
        return RESULT_ERR_NOT_FOUND;
    }

    Item unequipped = player->equipment.slots[slot];
    ActionResult addRes = inventory_add_item(&player->inventory, &unequipped);
    if (addRes != RESULT_OK) {
        return addRes;
    }

    memset(&player->equipment.slots[slot], 0, sizeof(Item));
    player->equipment.hasItem[slot] = false;

    player_recalculate_stats(player);
    return RESULT_OK;
}