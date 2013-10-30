package gui.dialog.tabpanel;

import gui.dialog.CouplingDialog;
import gui.dialog.collector.Collector;
import gui.dialog.tabpanel.InterpolationOptionPanel.InterpolationOptionListener;

import java.awt.BorderLayout;
import java.awt.Component;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Map;

import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.EmptyBorder;

import controller.GuiController;

public class InterpolationTabPanel extends TabPanel implements
		InterpolationOptionListener {

	private static final long serialVersionUID = -7108123285574614990L;

	private static final String TITLE_INTERPOLATION = "Interpolation";

	private Map<Integer, String> selectedInterpolations = new HashMap<Integer, String>();

	public InterpolationTabPanel(CouplingDialog parent, Collector collector,
			String transientStandardName, String grid1, String grid2) {
		super(parent, collector, transientStandardName, grid1, grid2);
		createLayout();
	}

	@Override
	protected void collect() {
		GuiController.getInstance().setCouplingData(transientStandardName,
				grid1, grid2,
				new ArrayList<String>(selectedInterpolations.values()));
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_INTERPOLATION);

		// center
		JPanel center = createCenterPanel();

		// center: interpolation methods
		JPanel interpolationMethods = createInterpolationMethodOptionsPanel();
		center.add(interpolationMethods);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
		pack();
	}

	private JPanel createInterpolationMethodOptionsPanel() {
		// the panel and its layout
		JPanel interpolationMethods = new JPanel();
		interpolationMethods.setLayout(new BoxLayout(interpolationMethods,
				BoxLayout.PAGE_AXIS));

		// label
		JLabel chooseLabel = new JLabel(
				"Choose preferred interpolation method.");
		chooseLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		chooseLabel.setBorder(new EmptyBorder(5, 5, 0, 5));
		interpolationMethods.add(chooseLabel);

		// provide 3 options
		JPanel option1 = new InterpolationOptionPanel(this, 0);
		JPanel option2 = new InterpolationOptionPanel(this, 1);
		JPanel option3 = new InterpolationOptionPanel(this, 2);

		// button for adding more options
		JButton newButton = new JButton("Add more interpolations");
		newButton.setAlignmentX(Component.CENTER_ALIGNMENT);
		// TODO add more JComboBoxes

		// add elements to panel
		interpolationMethods.add(option1);
		interpolationMethods.add(option2);
		interpolationMethods.add(option3);
		interpolationMethods.add(newButton);
		return interpolationMethods;
	}

	@Override
	public void update() {
		parent.pack();
	}

}
