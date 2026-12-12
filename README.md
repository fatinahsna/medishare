# MediShare: Unused Medicine Donation and Expiry Tracking System. 

MediShare is a C++ system that manages the donation and redistribution of unused medicines. Donors list unused, unexpired medicines, and administrators verify each batch, track its expiry date and match it to registered clinics or authorised recipients. Requests are handled in first-come, first-served order, and the batch nearest to expiry is allocated first.

The system supports adding, editing, deleting, displaying, searching and sorting records. It uses manually implemented linked lists, a queue, a hash table and a min-heap, together with Merge Sort and Linear Search, without STL containers. It also includes role-based login with encrypted passwords and file handling.

MediShare addresses medicine waste through expiry alerts, expiry-based prioritisation, verification and disposal tracking. Its effectiveness is measured by a waste report showing the quantities donated, distributed, expired and disposed, together with the waste reduction rate.
