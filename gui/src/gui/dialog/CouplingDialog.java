package gui.dialog;

import gui.dialog.collector.Collector;
import gui.dialog.collector.TabPanelCollectEventListener;
import gui.dialog.tabpanel.InterpolationTabPanel;
import gui.dialog.tabpanel.MoreTabPanel;
import gui.dialog.tabpanel.TabPanel.WindowSizeListener;
import gui.dialog.tabpanel.TimestepTabPanel;

import javax.swing.JDialog;
import javax.swing.JTabbedPane;

import xml.TimestepUnit;

import model.Connection;
import model.Model.DataCollection;

public class CouplingDialog extends JDialog implements WindowSizeListener {

	private static final long serialVersionUID = 5283512859321606370L;
	
	private static final String INTERPOLATION = "Interpolation";
	private static final String TIMESTEP = "Timestep";
	private static final String MORE = "More";
	
	protected Connection connection;

	public CouplingDialog(Connection connection, String transientStandardName,
			String gridNameLeft, String gridNameRight,
			String componentNameLeft, String componentNameRight, 
			TimestepUnit timestepUnit, DataCollection collection) {
		super();
		
		this.connection = connection;
		
		setTitle("Coupling " + transientStandardName);
		
		Collector collector = new Collector();
		
		InterpolationTabPanel interpolationTab = new InterpolationTabPanel(
				collector, connection, this, transientStandardName,
				gridNameLeft, gridNameRight, componentNameLeft,
				componentNameRight, collection);
		
		TimestepTabPanel timestepTab = new TimestepTabPanel(collector,
				connection, this, transientStandardName, gridNameLeft,
				gridNameRight, timestepUnit, collection);
		
		MoreTabPanel moreTab = new MoreTabPanel(collector, connection, this,
				transientStandardName, gridNameLeft, gridNameRight, collection);
		
		//TODO: deal only with one variable, don't need three
		TabPanelCollectEventListener interpolationTabListener = 
				new TabPanelCollectEventListener(interpolationTab);
		TabPanelCollectEventListener timestepTabListener = 
				new TabPanelCollectEventListener(timestepTab);
		TabPanelCollectEventListener moreTabListener =
				new TabPanelCollectEventListener(moreTab);
		
		collector.addCollectEventListener(interpolationTabListener);
		collector.addCollectEventListener(timestepTabListener);
		collector.addCollectEventListener(moreTabListener);
		
		JTabbedPane tabbedPane = new JTabbedPane();
		tabbedPane.addTab(INTERPOLATION, interpolationTab);
		tabbedPane.addTab(TIMESTEP, timestepTab);
		tabbedPane.addTab(MORE, moreTab);
		setContentPane(tabbedPane);
		pack();
	}

	@Override
	public void updateWindowSize() {
		pack();
	}

}
