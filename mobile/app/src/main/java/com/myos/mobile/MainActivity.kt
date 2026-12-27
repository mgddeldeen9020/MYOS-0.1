package com.myos.mobile

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Apps
import androidx.compose.material.icons.rounded.Folder
import androidx.compose.material.icons.rounded.Settings
import androidx.compose.material.icons.rounded.Widgets
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

private val Night = Color(0xFF070B16)
private val Panel = Color(0xCC151F33)
private val Cyan = Color(0xFF64E7FF)
private val Violet = Color(0xFF9A8CFF)

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            MaterialTheme {
                MyOSHome()
            }
        }
    }
}

@Composable
private fun MyOSHome() {
    Box(
        modifier = Modifier
            .fillMaxSize()
            .background(
                Brush.linearGradient(
                    colors = listOf(Night, Color(0xFF101A35), Color(0xFF17102C))
                )
            )
            .padding(horizontal = 22.dp, vertical = 28.dp)
    ) {
        Column(modifier = Modifier.fillMaxSize()) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text("MYOS", color = Color.White, fontSize = 18.sp, fontWeight = FontWeight.Black)
                Text("MOBILE  •  0.1", color = Cyan, fontSize = 11.sp, fontWeight = FontWeight.Bold)
            }

            Spacer(Modifier.height(42.dp))
            Text("YOUR SPACE.", color = Color.White, fontSize = 13.sp, letterSpacing = 3.sp)
            Text(
                "Beyond
Android.",
                color = Color.White,
                fontSize = 46.sp,
                lineHeight = 49.sp,
                fontWeight = FontWeight.ExtraBold
            )
            Spacer(Modifier.height(12.dp))
            Text("A new layer for your digital life.", color = Color(0xFFB6C4DC), fontSize = 14.sp)

            Spacer(Modifier.height(34.dp))
            Surface(
                modifier = Modifier.fillMaxWidth(),
                shape = RoundedCornerShape(28.dp),
                color = Panel
            ) {
                Column(Modifier.padding(20.dp)) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Box(
                            modifier = Modifier
                                .size(10.dp)
                                .background(Cyan, CircleShape)
                        )
                        Text("  SYSTEM OVERVIEW", color = Cyan, fontSize = 11.sp, fontWeight = FontWeight.Bold)
                    }
                    Spacer(Modifier.height(18.dp))
                    Text("Welcome to MyOS", color = Color.White, fontSize = 23.sp, fontWeight = FontWeight.Bold)
                    Spacer(Modifier.height(6.dp))
                    Text(
                        "Your personalized Android experience starts here.",
                        color = Color(0xFFB6C4DC),
                        fontSize = 13.sp
                    )
                    Spacer(Modifier.height(18.dp))
                    Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                        StatusChip("CORE", "Ready")
                        StatusChip("UI", "Preview")
                    }
                }
            }

            Spacer(Modifier.height(26.dp))
            Text("YOUR APPS", color = Color(0xFFB6C4DC), fontSize = 11.sp, letterSpacing = 2.sp)
            Spacer(Modifier.height(14.dp))
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                AppTile("Apps", Icons.Rounded.Apps)
                AppTile("Files", Icons.Rounded.Folder)
                AppTile("Widgets", Icons.Rounded.Widgets)
                AppTile("Settings", Icons.Rounded.Settings)
            }
            Spacer(Modifier.weight(1f))
            Surface(
                modifier = Modifier.fillMaxWidth(),
                shape = RoundedCornerShape(24.dp),
                color = Color(0xAA202B45)
            ) {
                Row(
                    modifier = Modifier.padding(vertical = 16.dp, horizontal = 20.dp),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text("MYOS MOBILE", color = Color.White, fontWeight = FontWeight.Bold, fontSize = 12.sp)
                    Text("BUILD 0001", color = Violet, fontWeight = FontWeight.Bold, fontSize = 10.sp)
                }
            }
        }
    }
}

@Composable
private fun StatusChip(label: String, value: String) {
    Surface(shape = RoundedCornerShape(50), color = Color(0xFF26334D)) {
        Row(
            modifier = Modifier.padding(horizontal = 12.dp, vertical = 8.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Text(label, color = Color(0xFF9DAEC9), fontSize = 10.sp, fontWeight = FontWeight.Bold)
            Text("  $value", color = Color.White, fontSize = 10.sp)
        }
    }
}

@Composable
private fun AppTile(label: String, icon: androidx.compose.ui.graphics.vector.ImageVector) {
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Surface(
            modifier = Modifier.size(58.dp),
            shape = RoundedCornerShape(19.dp),
            color = Color(0xFF24324D)
        ) {
            Box(contentAlignment = Alignment.Center) {
                Icon(icon, contentDescription = label, tint = Cyan, modifier = Modifier.size(27.dp))
            }
        }
        Spacer(Modifier.height(8.dp))
        Text(label, color = Color(0xFFDCE7FA), fontSize = 11.sp)
    }
}
