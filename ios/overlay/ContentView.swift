import SwiftUI
import AVFoundation
import Foundation

struct ContentView: View {
    @StateObject var whisperState = WhisperState()

    var body: some View {
        NavigationStack {
            VStack(spacing: 20) {
                // Language picker
                VStack(alignment: .leading, spacing: 8) {
                    Text("Language")
                        .font(.headline)
                    Picker("Language", selection: $whisperState.selectedLanguage) {
                        ForEach(WhisperState.languages, id: \.code) { lang in
                            Text(lang.name).tag(lang.code)
                        }
                    }
                    .pickerStyle(.segmented)
                }
                .padding(.horizontal)

                // Record button
                Button(action: {
                    Task {
                        await whisperState.toggleRecord()
                    }
                }) {
                    HStack {
                        Image(systemName: whisperState.isRecording ? "stop.circle.fill" : "mic.circle.fill")
                            .font(.title)
                        Text(whisperState.isRecording ? "Stop Recording" : "Start Recording")
                            .font(.headline)
                    }
                    .frame(maxWidth: .infinity)
                    .padding()
                    .background(whisperState.isRecording ? Color.red : Color.blue)
                    .foregroundColor(.white)
                    .cornerRadius(12)
                }
                .disabled(!whisperState.canTranscribe)
                .padding(.horizontal)

                // Transcription log
                VStack(alignment: .leading, spacing: 8) {
                    Text("Transcription")
                        .font(.headline)
                        .padding(.horizontal)

                    ScrollView {
                        Text(verbatim: whisperState.messageLog)
                            .frame(maxWidth: .infinity, alignment: .leading)
                            .textSelection(.enabled)
                    }
                    .font(.body)
                    .padding()
                    .background(Color.gray.opacity(0.1))
                    .cornerRadius(10)
                    .padding(.horizontal)
                }

                // Action buttons
                HStack(spacing: 12) {
                    Button("Clear") {
                        whisperState.messageLog = ""
                    }
                    .buttonStyle(.bordered)

                    Button("Copy") {
                        UIPasteboard.general.string = whisperState.messageLog
                    }
                    .buttonStyle(.bordered)
                }
                .padding(.horizontal)

                Spacer()
            }
            .navigationTitle("SST-AI")
            .navigationBarTitleDisplayMode(.large)
            .padding(.top)
        }
    }
}
