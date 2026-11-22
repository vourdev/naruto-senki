package com.zxakito.narutosenki;

/**
 * Returns the correct asset path for a character sprite sheet.
 * The native C++ side will receive this path and load the sprite via
 * Sprite::create(assetPath) (the standard Cocos2d‑x approach).
 *
 * For the Minator Edo‑Kcm variant we return the overlay texture path,
 * which the C++ code will treat as the visual for Minator.
 */
public class CharacterSpriteLoader {

    /**
     * @param characterId the identifier used by the game (e.g. "Yagura",
     *                    "ObitoUnmask", "Toneri", "Minator_EdoKcm").
     * @return the relative asset path inside the Android assets folder.
     */
    public static String getSpriteAssetPath(String characterId) {
        String base = "Characters/";

        // Variant: Minator together with the Edo‑Kcm skin.
        if ("Minator_EdoKcm".equals(characterId)) {
            // The overlay sheet placed in Minator/variant/EdoKcm/resource.png
            // is the visual we want to show for Minator with this skin.
            return base + "Minator/variant/EdoKcm/resource.png";
        }

        // Normal characters – each folder contains a single resource.png
        return base + characterId + "/resource.png";
    }
}
