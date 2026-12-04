## GROUP 44 Balance Ball Project

Hello reviewers!

### IF YOU ARE USING A RASPBERRY PI 5:
Go into the driver folder
First make dtbo and .ko run:
`make dtb`
and 
`make`

Then
`sudo dtoverlay -d . mygpio-dt.dtbo`
To load the device tree, then load in the driver with:
`sudo insmod mygpio.ko`

Go to the main folder of the project, then build and make the project with:
```
cmake -S . -B build
cd build
make
./balance_ball
```
### IF YOU ARE USING A RASPBERRY PI 4b:
Go into Pi4driver folder, and do:

`sudo dtoverlay -d . mygpio-dt.dtbo`
To load the device tree, then load in the driver with:
`sudo insmod mygpio.ko`

Then edit the file "balance_ball.cpp"
You have to change the lines 36 and 42:


auto led = std::make_shared<Led>("**/dev/mygpio-led**"); to  "**/dev/mygpio-led2**"

Button but27("**/dev/mygpio-btn0**", 27); to "**/dev/mygpio-but0**"



then you are good and can:
Go to the main folder of the project, then build and make the project with:
```
cmake -S . -B build
cd build
make
./balance_ball
```
