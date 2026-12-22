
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

    private void copyAudioAssets(AssetManager assets, File directory)
            throws IOException {

        String[] files = assets.list("audio");

        if (files == null) {
            throw new IOException("Could not list audio assets");
        }

        for (String name : files) {
            if (!name.endsWith(".wav") && !name.equals("manifest.txt")) {
                continue;
            }

            copyAsset(
                assets,
                "audio/" + name,
                new File(directory, name)
            );
        }
    }

    @Override
    protected String[] getArguments() {
        File gameDir = new File(getFilesDir(), "game");
        File fontDir = new File(getFilesDir(), "fonts");
        File audioDir = new File(getFilesDir(), "audio");

        if (!gameDir.exists() && !gameDir.mkdirs()) {
            throw new RuntimeException("Could not create game directory");
        }

        if (!fontDir.exists() && !fontDir.mkdirs()) {
            throw new RuntimeException("Could not create font directory");
        }

        if (!audioDir.exists() && !audioDir.mkdirs()) {
            throw new RuntimeException("Could not create audio directory");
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

            copyAudioAssets(assets, audioDir);

            return new String[] {
                new File(gameDir, files[0]).getAbsolutePath(),
                new File(gameDir, files[1]).getAbsolutePath(),
                new File(gameDir, files[2]).getAbsolutePath(),
                "--font",
                font.getAbsolutePath(),
                "--menu",
                "--audio-dir",
                audioDir.getAbsolutePath(),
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
