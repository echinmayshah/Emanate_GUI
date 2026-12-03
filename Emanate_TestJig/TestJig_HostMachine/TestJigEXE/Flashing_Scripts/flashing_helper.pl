#!/usr/bin/perl

use File::Find;
use List::Util 'first';
use Term::ANSIColor;

my (@listoF,$userinput,$findRoot,$isinstall,$flashtype);

$number_args = $#ARGV + 1;

if ($number_args >= 3) {
	print "Wrong number of command line arguments entered!\n";
	print "help: perl Flashing_Script.pl [ModuleID] [FirmwareType]";
	myprint("Flashing Result: FAILURE\n\n",'red');
	exit;
} else {
	$userinput = int($ARGV[0]);
	$flashtype = int($ARGV[1]);
}

$flashtype=0 if(!defined $flashtype);

my $head = "
┌──────────────────────────────────────────────────┐
|                Flashing Helper 1.0               |
+──────────────────────────────────────────────────+";
my $inp = "
| Please select the Chip to flash from below list  |
|   1.  MCU                                        |
|   2.  BLE                                        |
|   3.  cc1310                                     |
└──────────────────────────────────────────────────┘

Please Enter the Input here (1/2/3) :";

sub RetrieveAll {
    push (@listoF,$_,"\n");
}

sub myprint {
    my $print = shift @_;
    my $color = shift @_;
    if(defined $color){
        print colored( sprintf("%s", $print) , $color);
    }else{
        print "$print";
    }
}

sub verify_jlink_nrfjprog_packages {
    my $is_first_run = shift @_;
    $jlink = `JLinkExe --version`;
    print "Validating JLinkExe. ..  .... ";
    if($jlink =~ m/SEGGER J-Link Commander/ig){
        myprint("JLinkExe is installed\n",'green');
    }else{
        myprint("JLinkExe is not installed!!! Installing. ..  .... \n",'yellow');
        my $match = first { /JLink_Linux/ } @listoF;
        if($match =~ m/Jlink/ig){
            $isinstall = 1;
            system("sudo dpkg -i $match");
			print "JLinkExe is installed\n"
        } else {
            myprint("JLink package not available!!!\n",'red');
            print "please Download JLink_Linux_V720a_x86_64.deb\n";
            print "|-> and run \"sudo dpkg -i JLink_Linux_V720a_x86_64.deb\"\n\n";
            if($is_first_run){
                exit 1;
            }
        }
    }

    $nrfjprog = `nrfjprog --version`;
    print "Validating nrfjprog. ..  .... ";
    if($nrfjprog =~ m/nrfjprog version:/ig){
        myprint("nrfjprog is installed\n",'green');
    } else {
        if($nrfjprog =~ m/ERROR/ig){
            myprint("nrfjprog depends on JLink which might not installed properly\n",'red');
        } else {
            myprint("nfjprog is not installed!!! . ..  .... \n",'yellow');
            my $match = first { /nRF-Command-Line-Tools_10_12_1_Linux-amd64.deb/ } @listoF;
            if($match =~ m/nRF-Command-Line-Tools/ig){
                $isinstall = 1;
                system("sudo dpkg -i $match");
				print "nrfjprog is installed\n"
            } else {
                myprint("nRF-Command-Line-Tools package not available!!!\n",'red');
                print "please Download nRF-Command-Line-Tools_10_12_1_Linux-amd64.deb\n";
                print "|-> and run \"sudo dpkg -i nRF-Command-Line-Tools_10_12_1_Linux-amd64.deb\"\n\n";
                if($is_first_run){
                    exit 1;
                }
            }
        }
    }
}

sub takeuserinput {
    print $head;
    my $isinputvalid = 0;
    until($isinputvalid){
	print $inp;
	$userinput = <>;
	chomp($userinput);
	if($userinput =~ m/1|2|3/i){
	    print " User selected $userinput\n";
	    $isinputvalid = 1;
	}else{
	    myprint(" please enter valid input!!!\n",'red');
	}
    }
 
	print "Please Enter which binary to Flash (Testjig:0 | Production:1) :";
	$flashtype = <>;
	chomp($flashtype);
	if($flashtype =~ m/0|1/i){
	    print " User selected $userinput\n";
	    $number_args = 1;
	}else{
	    myprint(" please enter valid input!!!\n",'red');
	}
	print("number_args:$number_args userinput:$userinput\n");
}

sub runsubscript {
    my $flashscript = shift @_;
    # escape `space` OR `(` OR `)` in file path with \
    $flashscript =~ s/ /\\ /g;
    $flashscript =~ s/\(/\\(/g;
    $flashscript =~ s/\)/\\)/g;
    print " found script: [$flashscript]\n";
    my $res = `sh $flashscript`;
    print "\noutput: \n"; print "-"x75; print "\n$res\n"; print "-"x75; print "\n\n";
    if((($res =~ m/O.K./ig) || ($res =~ m/OK/g)) && ($res !~ m/ERROR/ig)){
        if($res =~ m/Cannot connect to target/ig) {
            myprint("Flashing Result: FAILURE\n\n",'red');
            myprint("Tips: Please Power on the AirBoxOne and connect JLink debugger properly and try again...\n",'blue');
        } elsif($res =~ m/Failed to open file/ig) {
		myprint("Flashing Result: FAILURE\n\n",'red');
		myprint("Tips: Please check if binary file is present...\n",'blue');
	} else {
            myprint("Flashing Result: SUCCESS\n\n",'green');
        }
        return 0;
    } else {
        myprint("Flashing Result: FAILURE\n\n",'red');
        if($res =~ m/Cannot connect to J-Link/ig){
            myprint("Tips: Please connect JLink debugger properly and try again...\n",'blue');
        } elsif($res =~ m/41/ig){
            myprint("Tips: Please connect JLink debugger try again...\n",'blue');
        }
        return 1;
    }
}

$findRoot = Cwd::realpath(".");      #($ARGV[0] || ".");
find({ wanted => \&RetrieveAll, no_chdir => 1 }, $findRoot);

print "\n";

if ($number_args == 0) {
	takeuserinput();

	my $match;
	if ($userinput == 1) {
	    if ($flashtype == 0) {
		    $match = first { /Flash_Testjig_mcu.sh/ } @listoF;
	    } else {
		    $match = first { /Flash_Production_mcu.sh/ } @listoF;
	    }
	    if (defined $match) {
		runsubscript($match);
	    } else {
		myprint("No Flashing script [Flash_mcu.sh] available!!!\n",'red');
		myprint("Flashing Result: FAILURE\n\n",'red');
		exit 1;
	    }
	} elsif ($userinput == 2) {
            if ($flashtype == 0) {
                    $match = first { /Flash_Testjig_BLE.sh/ } @listoF;
            } else {
                    $match = first { /Flash_Production_BLE.sh/ } @listoF;
            }
	    if (defined $match) {
			runsubscript($match);
	    } else {
		myprint("No Flashing script [Flash_BLE.sh] available!!!\n",'red');
		myprint("Flashing Result: FAILURE\n\n",'red');
			exit 1;
	    }
	} elsif ($userinput == 3) {
            if ($flashtype == 0) {
                    $match = first { /Flash_Testjig_cc1310.sh/ } @listoF;
            } else {
                    $match = first { /Flash_Production_cc1310.sh/ } @listoF;
            }
	    if (defined $match) {
			runsubscript($match);
	    } else {
			myprint("No Flashing script [Flash_cc1310.sh] available!!!\n",'red');
            myprint("Flashing Result: FAILURE\n\n",'red');
			exit 1;
	    }
	}

} elsif (($number_args == 1 || $number_args == 2) && $userinput >= 1 && $userinput <= 3) {

	my $match;
	if ($userinput == 1) {
	    if ($flashtype == 0) {
		    $match = first { /Flash_Testjig_mcu.sh/ } @listoF;
	    } else {
		    $match = first { /Flash_Production_mcu.sh/ } @listoF;
	    }
	    if (defined $match) {
		runsubscript($match);
	    } else {
		myprint("No Flashing script [Flash_mcu.sh] available!!!\n",'red');
		myprint("Flashing Result: FAILURE\n\n",'red');
		exit 1;
	    }
	} elsif ($userinput == 2) {
            if ($flashtype == 0) {
                    $match = first { /Flash_Testjig_BLE.sh/ } @listoF;
            } else {
                    $match = first { /Flash_Production_BLE.sh/ } @listoF;
            }
	    if (defined $match) {
			runsubscript($match);
	    } else {
		myprint("No Flashing script [Flash_BLE.sh] available!!!\n",'red');
		myprint("Flashing Result: FAILURE\n\n",'red');
			exit 1;
	    }
	} elsif ($userinput == 3) {
            if ($flashtype == 0) {
                    $match = first { /Flash_Testjig_cc1310.sh/ } @listoF;
            } else {
                    $match = first { /Flash_Production_cc1310.sh/ } @listoF;
            }
	    if (defined $match) {
			runsubscript($match);
	    } else {
			myprint("No Flashing script [Flash_cc1310.sh] available!!!\n",'red');
            myprint("Flashing Result: FAILURE\n\n",'red');
			exit 1;
	    }
	}

} elsif ($userinput == 0) {
	verify_jlink_nrfjprog_packages(0);
	if($$isinstall){
	    verify_jlink_nrfjprog_packages(1);
	}

} else {
	myprint("Invalid command line argument provided!\n",'red');
	myprint("Flashing Result: FAILURE\n\n",'red');
	print("number_args:$number_args userinput:$userinput\n");
	exit 1;
}
