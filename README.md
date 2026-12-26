# BurstRF - 1.0
This application is meant to be an MVP SigMF annotation editor.

## TODO

## file name
* ~~text box in bottom left corner of screen, for file name.~~
* ~~give buffer so it doesn't overlap w/spectrogram.~~

## axes
* ~~limit vertical height to have margins on top and bottom of spectrogram.~~

* Look into using the Model class for QML? - implement in C++ to support frontend views?

## Annotation Visuals
1. ~Allow the user to select & edit a tag corresponding to the `core:label` field.~
2. ~Allow existing boxes to be adjusted (click & drag).~
3. ~Allow user to select & delete a bounding box.~
4. Allow user to add a new bounding box.

### Building Backend
1. ~Load entire file's vector of `sigmf_io::Annotation`s.~
2. ~Convert them, at file load time, to `QAnnotations` (pass `sigmf_io::Annotation` copy to `QAnnotation` object at construction).~

> **NOTE:** When the frontend writes/updates the bounding box for a QAnnotation, instead of writing values on the QAnnotation object, it should immediately convert from the UI coordinate system to the RF coordinate system, then save the change to the copy of the `sigmf_io::Annotation` it owns.

3. ~Store the QAnnotations in a QList, so the QML side understands it.~
4. ~On SpecViewer, expose the `QList<QAnnotation>`s to the frontend for editing.~
5. ~Expose the correct functions/properties on `QAnnotation` to get/set values from the frontend.~

> NEXT: Map backend properties & array to frontend...

6. When the user hits the **save** button, write the `sigmf_io::Annotations` back to disk.

* `sigmf_io::Metadata` -> no way to clear all existing annotations or replace all or reference annotations directly... may be a problem when trying to write changes back to disk.
* `sigmf_io::Metadata` -> provide freq_bottom & freq_top of the capture for the user.

### These after backend annotations are configured.
5. Add undo/redo capabilities??? (this will have to wait until backend annotation stuff gets worked out).
6. Add save capabilities...
---
* There should almost be a bridge class/namespace that has static functions just for converting between the viewport's domain and the raw signal data domain.
* refactor UI classes -> spectrogram UI class!!!
* need to fix an issue with some smaller files not loading/crashing -> seems to be related to how spectrograms are generated? Smaller files causing crash because attempts to load more chunks than exists?
* when tool/spectrogram crashes, an error message should be displayed to the user to copy/paste & send to me...
* work on efficiency/worker count for generating spectrogram chunks - consistently unrendered frames.
* maybe a race condition in the spectrogram dB scaling - same file gets different visual ranges each time, unsure why...
* should add most of the match on the tick marks to burstRF backend -  shouldn't be UI logic...
* when adjusting window width, x-axis tick marks are squeezed to fit in the window - this means that they are no longer accurate...
* fix file naming convention to match sigmf_io.
* fix namespacing to the burstrf equivalent of sigmf_io.
* Refactor Spectrogram code - break into subroutines.
    - ~make setters for Params!~
    - later, need to update params value-setting to consider all values when setting a parameter - if a user sets values out-of-order, the guards may not catch an issue (user sets noverlap before setting nperseg, and the values drift out-of-sync).
        - check at UI level or at the Params object level?...
* For some reason the spectrogram scaling acts up when switching between files -> the dynamic range-picker is either not running properly when going between files or is not being run at all (using last file's range). Not sure what's up...

* generated half of 0.1 - need to understand properly before continuing.
* ~Add in File Select button for dataset.~
* ~libsigmf integration.~
* ~FFT (KissFFT?) integration.~
* Implement spectrogram logic (using fake data).
    * Write function to generate fake data.
    * write function to generate spectrogram from IQ samples.
    * integrate with UI parameters.
* Add in code to load IQ data from dataset (spectrogram with real data).
* Add in code to generate spectrogram images from IQ data.
* MAKE SURE TO TIE FRONTEND variables to backend rendering:
    - flickable content height - same as total spectrogram height.
    - image chunk width & height - same as spectrogram chunks.
    - resizing shouldn't mess up view (image should not be scaled ever).
    - ...others?
    
* Maybe for later... a useful abstraction is "User-filled Struct/Values". This is a class that defines convenience functions related to  both throwing errors and returning std::expected<> values. Inherit from this class to build a struct that can either throw when an invalid value is set or return a std::expected value. This would help with implementing any classes that require user input, helping define an interface that provides easy ways to handle invalid user input.

### Initial Rendering
* Focus should NOT be trying to render a file -> it should be to render captures within a file, since captures contain the frequency key:
    * User picks a file to view.
    * Visuals initially load the captures for viewing in order.
    * If a capture is above the in-view block size (constant, 400_000 samples? Whatever fills 2 viewports?) then chunk the capture as well for viewing - avoid OOM issues.
    * If a capture is less than the in-view block size, need to render the full capture plus parts of the next capture(s). We will fill up the in-memory viewport block, irrespective of the capture's size.
* Captures should be de-marked visually, especially when a frequency shift occurs between blocks.
* Channels should be split between multiple views (with an option to tab between them OR to do a pop-out).
* Eventually, we stack SigMF Collections on top of this to allow a user to view multiple files as a stream.

## Setup

1. git clone https://github.com/Edwin-Sanchez2003/BurstRF.git
2. sudo dnf install nlohmann-json-devel
3. Open project in QtCreator.

## 0.1 User Story
1. Open the application.
2. Click select file button - file dialog opens.
3. User selects a file (.sigmf-meta). (Check user input!)
4. Backend is cleared & re-initialized w/new dataset; Display name is updated; Spectrogram View is cleared & initial view is populated.
5. User scrolls around flickable - frontend triggers loading from backend.
6. Back to 2 or quit app.

## 1.0 Requirements

### 0.1 - Spectrogram Viewer
* Button to select a .sigmf-meta file.
* Dataset/File name displayed center/top of screen.
* Spectrogram of dataset in center view.
    * must be able to scroll up & down.
    * must be able to plot freq & time axes.

### 0.2 - Annotation Editor
* plot annotations on spectrogram (bboxes w/label).
* edit existing annotations (drag bbox corners).
* edit annotation label.
* delete annotations.
* add/create new annotations.
* save edits made overtop .sigmf-meta file.
* Undo/Redo annotation actions.

### 0.3 - Python Plugin Interface
* Un Annotation generation script on just what's in the viewport *or* the entire file.
    * This must be cancelable.
* Select script/python interpreter/Environment from a drop-down.
* Annotations must be undo/redo-able.

## Final Stop Before Finishing 1.0
* Review for bugs/potential errors...

## Front End
* Button/File Dialog (File Select)
* Dataset Name (Display Text)
* Spectrogram Viewport (Flickable + Scrollbar)
    * Edit Annotation bounding box corners
    * Edit Annotation Label Text Box
* Annotation Add Button
* Python File Select Button
* Python Environment/Interpreter Select Button.

## Dependencies
* libsigmf (SigMF file support) - https://github.com/SigMF/libsigmf
    * flatbuffers - https://flatbuffers.dev/
* KissFFT (FFT) - https://github.com/mborgerding/kissfft
