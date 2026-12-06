#pragma once

#include "database/weapons.h"

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Renders the weapon catalogue and its management controls. */
    class Weapons final {
        std::vector<database::weapons::Weapon> entries;
        std::size_t page = 0;
        bool available = false;
        bool deleting = false;
        std::size_t selection = 0;
        std::size_t previousPage = 0;
        bool previousDeleting = false;

        void drawEntries(ST7796S::MSP4021& tft) const;

    public:
        /** @brief Navigation result or request concerning the selected entry. */
        enum class Action { None, Home, PageChanged, Add, Edit, Remove };
        /** @brief Reloads the catalogue from SD and opens its first page. */
        void open();
        /**
         * @brief Draws the catalogue or updates the changed rows and controls.
         * @param tft Initialized display instance.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool fullRedraw);
        /**
         * @brief Handles pagination, removal mode and entry selection.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y);
        /** @return The zero-based catalogue index captured for Action::Edit or Action::Remove. */
        std::size_t selectedIndex() const { return selection; }
        /** @return Name of the selected entry. The reference remains valid until open() reloads the list. */
        const std::string& selectedName() const { return entries[selection].name; }
        /** @return The selected entry's configured maximum shot count, or zero when unspecified. */
        uint64_t selectedMaxShots() const { return entries[selection].maxShots; }
        /** @return The selected entry's energy in millijoules, or zero when unspecified. */
        uint32_t selectedEnergyMilliJoules() const { return entries[selection].energyMilliJoules; }
    };
}
