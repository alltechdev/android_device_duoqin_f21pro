/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package org.lineageos.updater.util

import android.os.Build
import android.ota.nano.OtaPackageMetadata.OtaMetadata
import java.io.File
import java.io.IOException
import java.util.zip.ZipFile

class OtaMetadataParser @Throws(IOException::class) constructor(file: File) {
    val sdkLevel: Int
    val securityPatchLevel: String
    val timestamp: Long
    val isABUpdate: Boolean

    init {
        val metadata = ZipFile(file).use { zip ->
            val data = readMetadata(zip)
            if (Build.DEVICE == "f21pro") checkF21Package(zip, data)
            data
        }
        isABUpdate = when (metadata.type) {
            OtaMetadata.AB -> true
            OtaMetadata.BLOCK -> false
            // OtaMetadata.BRICK -> false
            else -> throw IOException("Unsupported OTA type: ${metadata.type}")
        }

        val postcondition = metadata.postcondition
        sdkLevel = postcondition.sdkLevel.toInt()
        securityPatchLevel = postcondition.securityPatchLevel
        timestamp = postcondition.timestamp
    }

    companion object {
        private const val EDITION = "META-INF/com/android/f21-ota-edition"

        // Called for verified local downloads and imports before dispatch.
        private fun checkF21Package(zip: ZipFile, data: OtaMetadata) {
            val post = data.postcondition ?: throw IOException("Missing target")
            val pre = data.precondition ?: throw IOException("Missing source")
            if (data.type != OtaMetadata.AB || data.downgrade || data.splDowngrade ||
                data.wipe || data.retrofitDynamicPartitions ||
                pre.device.singleOrNull() != Build.DEVICE ||
                post.device.singleOrNull() != Build.DEVICE ||
                post.timestamp <= Build.TIME / 1000L ||
                post.sdkLevel.toIntOrNull() != Build.VERSION.SDK_INT ||
                post.securityPatchLevel < Build.VERSION.SECURITY_PATCH ||
                (pre.build.isNotEmpty() && Build.FINGERPRINT !in pre.build)
            ) throw IOException("Incompatible F21 update")

            val local = File("/system/etc/f21-ota-edition").readText()
            val marker = zip.getEntry(EDITION) ?: throw IOException("Missing edition")
            if ((local != "vanilla\n" && local != "gapps\n") ||
                marker.method != java.util.zip.ZipEntry.STORED ||
                marker.size != local.length.toLong() ||
                zip.stream().filter { it.name == EDITION }.count() != 1L ||
                zip.getInputStream(marker).use { it.readNBytes(9).decodeToString() } != local
            ) throw IOException("Wrong F21 edition")
        }

        private const val METADATA_PROTO_NAME = "META-INF/com/android/metadata.pb"

        @Throws(IOException::class)
        private fun readMetadata(zipFile: ZipFile): OtaMetadata {
            val entry = zipFile.getEntry(METADATA_PROTO_NAME)
                ?: throw IOException("Couldn't find $METADATA_PROTO_NAME in ${zipFile.name}")

            return zipFile.getInputStream(entry).use { input ->
                OtaMetadata.parseFrom(input.readBytes())
            }
        }
    }
}
