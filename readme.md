# Repository setup for Vanteon
Clone the repositiory from our own server using one of two commands:
```
git clone git@orion.vanteon.com:IMI/Bootloader
```
OR
```
git clone http://orion.vanteon.com/IMI/Bootloader.git
```
NOTE: Using http may not allow large amounts of data to be pushed

After cloning run the following commands to allow pushes and pulls from IMI's server.
```
cd Bootloader
git remote add upstream  https://bitbucket.org/ldanzer/ecp_firmware
```

# Pushing to IMI
```
git push upstream <branch>
```
# Loading Projects into Eclipse
* Open Eclipse (2019-06-R)
* Choose the workspace as the git repo */Bootloader* OR */ecp_firmware*
* File->Import  General->Existing Projects into Workspace
* Select the Root Directory as the */Bootloader* OR */ecp_firmware* folder (Should be default)
* In Projects window, select the projects you want to import (Application AND Bootloader)
* Click Finish

# Building a Project from Eclipse
Open a windows shell and Navigate to */Bootloader* OR */ecp_firmware* / *Application* OR *Bootloader* (For example: `cd /Bootloader/Application`):
```
mkdir Debug
cd Debug
cmake -G Ninja .. -DCMAKE_TOOLCHAIN_FILE=../arm-gcc-toolchain.cmake -DCMAKE_BUILD_TYPE=Debug
```
In Eclipse Right click on the project and click **Build Project**. The console should show the progress of the project being built

# Debug a project

From the top left of eclipse select **Debug** and ***ECP* OR *Bootloader* Debug** from the two drop down menus.

Than click the **Debug** button, and it should start your application in the vector application code. (Note it doesn't start in Main).