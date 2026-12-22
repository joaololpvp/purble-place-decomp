package com.purbleplace.game;

import android.content.res.AssetManager;
import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;

public class PurblePlaceActivity extends SDLActivity {

    private void copyAsset(AssetManager assets, String name, File destination)
            throws IOException {

        try (
            InputStream input = assets.open(name);
            FileOutputStream output = new FileOutputStream(destination)
        ) {
            byte[] buffer = new byte[8192];
            int count;

            while ((count = input.read(buffer)) != -1) {
                output.write(buffer, 0, count);
            }
        }
    }

    @Override
    protected String[] getArguments() {
        File gameDir = new File(getFilesDir(), "game");
        File fontDir = new File(getFilesDir(), "fonts");

        if (!gameDir.exists() && !gameDir.mkdirs()) {
            throw new RuntimeException("Could not create game directory");
        }

        if (!fontDir.exists() && !fontDir.mkdirs()) {
            throw new RuntimeException("Could not create font directory");
        }

        try {
            AssetManager assets = getAssets();

            String[] files = {
                "PurblePlace.dll",
                "PurblePlace2.dll",
                "CardGames.dll"
            };

            for (String name : files) {
                copyAsset(
                    assets,
                    "game/" + name,
                    new File(gameDir, name)
                );
            }

            File font = new File(fontDir, "arial.ttf");
            copyAsset(assets, "fonts/arial.ttf", font);

            return new String[] {
                new File(gameDir, files[0]).getAbsolutePath(),
                new File(gameDir, files[1]).getAbsolutePath(),
                new File(gameDir, files[2]).getAbsolutePath(),
                "--font",
                font.getAbsolutePath(),
                "--menu",
                "--mute"
            };

        } catch (IOException e) {
            throw new RuntimeException("Could not extract game resources", e);
        }
    }

    @Override
protected String[] getLibraries() {
    return new String[] {
        "SDL3",
        "SDL3_ttf",
        "main"
    };
}
}