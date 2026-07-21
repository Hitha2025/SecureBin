package com.hitha.securebin;

import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.widget.Button;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;

import com.google.firebase.database.*;

import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.TimeZone;

public class MainActivity extends AppCompatActivity {

    TextView fillPercentageText, locationText, lastUpdatedText;
    Button openMapButton;

    DatabaseReference binRef;
    String currentLocationLink = "";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

// Initialize UI
        fillPercentageText = findViewById(R.id.fillPercentageText);
        locationText = findViewById(R.id.locationText);
        lastUpdatedText = findViewById(R.id.lastUpdatedText);
        openMapButton = findViewById(R.id.openMapButton);

// Firebase reference
        binRef = FirebaseDatabase.getInstance()
                .getReference("bin")
                .child("bin1");

// 🔥 MAIN LOGIC (VERY IMPORTANT)
        binRef.addValueEventListener(new ValueEventListener() {
            @Override
            public void onDataChange(@NonNull DataSnapshot snapshot) {

                if (snapshot.exists()) {

                    Boolean binFull = snapshot.child("binFull").getValue(Boolean.class);
                    Double distance = snapshot.child("distance").getValue(Double.class);
                    String location = snapshot.child("locationLink").getValue(String.class);
                    Long lastUpdated = snapshot.child("lastUpdated").getValue(Long.class);

// BIN STATUS
                    if (binFull != null) {
                        if (binFull) {
                            fillPercentageText.setText("🚨 BIN FULL");
                            fillPercentageText.setTextColor(Color.RED);
                        } else {
                            fillPercentageText.setText("✅ BIN NOT FULL");
                            fillPercentageText.setTextColor(Color.GREEN);
                        }
                    }

// DISTANCE
                    if (distance != null) {
                        fillPercentageText.append("\nDistance: " + String.format("%.2f", distance) + " cm");
                    }

// LOCATION
                    if (location != null && !location.isEmpty()) {
                        locationText.setText(location);
                        currentLocationLink = location;
                    } else {
                        locationText.setText("Location not available");
                        currentLocationLink = "";
                    }

// LAST UPDATED
                    if (lastUpdated != null) {
                        SimpleDateFormat sdf = new SimpleDateFormat(
                                "dd MMM yyyy hh:mm:ss a",
                                Locale.getDefault());
                        sdf.setTimeZone(TimeZone.getDefault());
                        String formattedTime = sdf.format(new Date(lastUpdated));
                        lastUpdatedText.setText("Last Updated: " + formattedTime);
                    }
                }
            }

            @Override
            public void onCancelled(@NonNull DatabaseError error) {
                lastUpdatedText.setText("Database Error");
            }
        });

// OPEN MAP BUTTON
        openMapButton.setOnClickListener(v -> {
            if (!currentLocationLink.isEmpty()) {
                Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse(currentLocationLink));
                startActivity(intent);
            }
        });
    }
}


