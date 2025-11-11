# Blueberry Driver (Skeleton)

This is a placeholder KMDF driver for future filesystem/object namespace isolation features (e.g., minifilter for path virtualization, object manager directory virtualization, network compartment helpers).

Building and installing Windows kernel drivers is dangerous and requires the Windows Driver Kit (WDK), appropriate test signing, a test machine, and careful review.

For now, this directory only contains a minimal driver source and no project files. When you are ready to proceed:

- Install WDK that matches your Visual Studio toolset
- Create a KMDF driver project in Visual Studio
- Add `Driver.c` as the entry point
- Implement features incrementally; start with a simple device that does nothing (passive)

Do not deploy to production systems.
